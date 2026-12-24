/**
 *  MIT License
 *  Copyright (c) Pavel Hromada
 *  See accompanying LICENSE file
 */

#include <QDateTime>
#include <QInputMethodEvent>
#include <QGuiApplication>
#include <QString>
#include <QStringList>
#include <QQuickItem>
#include <QScopeGuard>
#include "openvirtualkeyboardinputcontext.h"
#include "keyboardcreator.h"
#include "injectedkeyboardpositioner.h"
#include "keyboardwindowpositioner.h"
#include "keypressinterceptor.h"
#include "key.h"
#include "utils.h"

OpenVirtualKeyboardInputContext::OpenVirtualKeyboardInputContext( const QStringList& params )
{
    const bool animated    = params.contains( QStringLiteral("animateRollout"), Qt::CaseInsensitive );
    const bool inOwnWindow = params.contains( QStringLiteral("ownWindow"), Qt::CaseInsensitive );
    const bool noScroll =
        params.contains( QStringLiteral( "noContentScrolling" ), Qt::CaseInsensitive );

    qApp->setProperty( "openVirtualKeyboard", QVariant::fromValue<QObject*>( this ));
    _keyboardComponentUrl = inOwnWindow ? QUrl( "qrc:///ovk/qml/KeyboardWindow.qml" )
                                        : QUrl( "qrc:///ovk/qml/Keyboard.qml" );

    if (params.contains( QStringLiteral("immediateLoading"), Qt::CaseInsensitive ))
        loadKeyboard();

    _positioner.reset( createPositioner( inOwnWindow, noScroll ));
    _positioner->enableAnimation( animated );

    connect( qGuiApp, &QGuiApplication::applicationStateChanged, this, []( Qt::ApplicationState s ){
        if (s == Qt::ApplicationInactive)
            qGuiApp->inputMethod()->hide();
    });
}

OpenVirtualKeyboardInputContext::~OpenVirtualKeyboardInputContext() = default;

bool OpenVirtualKeyboardInputContext::isValid() const
{
    return true;
}

void OpenVirtualKeyboardInputContext::setFocusObject( QObject* object )
{
    if (_focusObject != object) { // the field is left
        _entered.invalidate();
        setVoiceOn( false );
        _asked = false;
    }
    _focusObject = object;
    _positioner->updateFocusItem( imEnabledFocusItem() );
    setupTextChangedListener();
    updateEnterKeyAction();
    updateInputMethodHints();
    if (_visible && !imEnabledFocusItem()) // nothing to type in any more
        hideInputPanel();
}

// A page is one item with many fields: which one has the focus, whether any has, and where its cursor is, change
// while the focus object stays the same.
void OpenVirtualKeyboardInputContext::update( Qt::InputMethodQueries queries )
{
    // While the key is on the keyboard writes nothing but final words, so a field that tells again what it is
    // (its hints, whether it takes text) shortly after none of them was told so by something else: inside a page
    // the focus went to another field (a page is one focus object, and what it answers then may still be the old
    // field's). The key goes off (K4), says so, and what was being heard is dropped. A field that only moved (the
    // keyboard lifts the window, a list scrolls) tells of its cursor's place alone, and the key stays on.
    if (_voiceOn && ( queries & ( Qt::ImHints | Qt::ImEnabled ))
        && !( _wrote.isValid() && _wrote.elapsed() < WroteEcho ))
        setVoiceOn( false );

    if (queries & ( Qt::ImEnabled | Qt::ImHints )) {
        auto item = imEnabledFocusItem();
        _positioner->updateFocusItem( item );
        if (!item) {
            updateInputMethodHints();
            setVoiceOn( false );
            _asked = false;
            if (_visible)
                hideInputPanel();
        } else {
            const int hints = item->inputMethodQuery( Qt::ImHints ).toInt();
            if (hints != _hints)
                updateInputMethodHints();
            if (_asked && !_visible && _keyboardCreated)
                show();
        }
    }
    if (_visible && ( queries & ( Qt::ImCursorRectangle | Qt::ImEnabled )))
        _positioner->updateCursor();
}

QRectF OpenVirtualKeyboardInputContext::keyboardRect() const
{
    auto keyboard = _keyboardCreator ? qobject_cast<QQuickItem*>( _keyboardCreator->keyboardObject() ) : nullptr;
    return keyboard && _visible ? keyboard->mapRectToScene( keyboard->boundingRect() ) : QRectF();
}

void OpenVirtualKeyboardInputContext::setAllowed( bool allowed )
{
    if (_allowed == allowed)
        return;
    _allowed = allowed;
    if (!allowed) {
        const bool asked = _asked;
        setVoiceOn( false );
        if (_visible)
            hideInputPanel();
        _asked = asked;
    } else if (_asked) {
        showInputPanel();
    }
    emit allowedChanged();
}

void OpenVirtualKeyboardInputContext::setVoiceAllowed( bool allowed )
{
    if (_voiceAllowed == allowed)
        return;
    _voiceAllowed = allowed;
    if (!allowed)
        setVoiceOn( false );
    emit voiceEnabledChanged();
}

void OpenVirtualKeyboardInputContext::setSecret( bool secret )
{
    if (_secret == secret)
        return;
    _secret = secret;
    if (secret)
        setVoiceOn( false );
    emit voiceEnabledChanged();
}

void OpenVirtualKeyboardInputContext::setRoom( const QSizeF& room )
{
    if (_room == room)
        return;
    _room = room;
    emit roomChanged();
    emitKeyboardRectChanged();
}

bool OpenVirtualKeyboardInputContext::isAnimating() const
{
    return _positioner->isAnimating();
}

void OpenVirtualKeyboardInputContext::showInputPanel()
{
    if (_entered.isValid() && _entered.elapsed() < 600)
        return;
    _asked = true;
    if (!_allowed)
        return;
    if (_keyboardCreated) {
        updateInputMethodHints();
        show();
    } else {
        loadKeyboard();
    }
}

void OpenVirtualKeyboardInputContext::hideInputPanel()
{
    setVoiceOn( false );
    _asked = false;
    _visible = false;
    _positioner->hide();
    emitInputPanelVisibleChanged();
    setLayoutType( KeyboardLayoutType::Alphabet );
    setShiftOn( false );
    setShiftLocked( false );
}

bool OpenVirtualKeyboardInputContext::isInputPanelVisible() const
{
    return _visible;
}

bool OpenVirtualKeyboardInputContext::shiftOn() const
{
    return _shiftOn;
}

bool OpenVirtualKeyboardInputContext::shiftLocked() const
{
    return _shiftLocked;
}

KeyboardLayoutType::Type OpenVirtualKeyboardInputContext::layoutType() const
{
    return _layoutType;
}

bool OpenVirtualKeyboardInputContext::enterKeyActionEnabled() const
{
    return _enterKeyActionEnabled;
}

Qt::EnterKeyType OpenVirtualKeyboardInputContext::enterKeyAction() const
{
    return _enterKeyAction;
}

KeyboardLayoutsProvider* OpenVirtualKeyboardInputContext::layoutProvider() const
{
    return _layoutsProvider.get();
}

void OpenVirtualKeyboardInputContext::onKeyClicked( Key* key )
{
    if (!key)
        return;

    if (key->type() != Key::Voice) // whoever types, does not speak
        setVoiceOn( false );

    switch ( key->type() ) {
        case Key::KeyDefault:
            handleKeyClicked( key->text() );
            break;
        case Key::Space:
            handleKeyClicked( QStringLiteral( " " ));
            break;
        case Key::Backspace:
            handleBackspace();
            break;
        case Key::Shift:
            handleShiftKey();
            break;
        case Key::Enter:
            handleEnter();
            break;
        case Key::Symbol:
            handleSymbolKey();
            break;
        case Key::NextPage:
            _layoutsProvider->incrementPageForLayoutType( _layoutType );
            break;
        case Key::Hide:
            QGuiApplication::inputMethod()->hide();
            break;
        case Key::Language:
            // noop, this is handled via QML
            break;
        case Key::Voice:
            setVoiceOn( !_voiceOn );
            break;
    }
}

void OpenVirtualKeyboardInputContext::onAlternativeSelected()
{
    const auto character = _positioner->selectedAlternative();
    if (!character.isEmpty())
        handleKeyClicked( character );
}

void OpenVirtualKeyboardInputContext::setupTextChangedListener()
{
    static QMetaObject::Connection connection{};

    // as first try to discard connection to previously connected focus object
    QObject::disconnect( connection );

    auto item = imEnabledFocusItem();
    if (!item)
        return;

    const auto text = item->property( "text" );
    if (!text.isValid())
        return;

    auto mo = item->metaObject();
    int index = metaObject()->indexOfMethod( "onTextChanged()" );
    connection = connect( item,
                          mo->property( mo->indexOfProperty( "text" )).notifySignal(),
                          this,
                          metaObject()->method( index ));
}

bool OpenVirtualKeyboardInputContext::shiftEnabled() const
{
    return _shiftEnabled;
}

void OpenVirtualKeyboardInputContext::setShiftOn( bool shiftOn )
{
    if (_shiftOn == shiftOn)
        return;

    _shiftOn = shiftOn;
    emit shiftOnChanged();
}

void OpenVirtualKeyboardInputContext::setShiftLocked( bool shiftLocked )
{
    if (_shiftLocked == shiftLocked)
        return;

    _shiftLocked = shiftLocked;
    emit shiftLockedChanged();
}

void OpenVirtualKeyboardInputContext::setVoiceOn( bool on )
{
    if (on && !voiceEnabled())
        return;
    if (_voiceOn == on)
        return;
    _voiceOn = on;
    if (on)
        setNotice( QString() );
    if (!on)
        setHeard( QString() ); // what was still being heard is dropped, never half-written (K1)
    emit voiceOnChanged();
    emit voiceRequested( on );
}

// Words being heard are shown on the keyboard and never put into the field: a page (Chromium) and Qt's own fields
// write what stands in preedit when their focus moves, so a half-heard sentence would be half-written (K1, K4).
// Final words are written. While the key is off nothing that still comes is written (K15).
void OpenVirtualKeyboardInputContext::voiceText( const QString& text, bool final )
{
    if (!_focusObject || !_voiceOn)
        return;
    if (!final) {
        setHeard( text );
        return;
    }
    setHeard( QString() );
    if (text.isEmpty())
        return;
    QInputMethodEvent event;
    event.setCommitString( spacedAfterField( text ));
    _wrote.start();
    QGuiApplication::sendEvent( _focusObject, &event );
}

// A sentence of the application's for the person, as why nobody hears.
void OpenVirtualKeyboardInputContext::setNotice( const QString& notice )
{
    if (notice.isEmpty()) {
        _noticeEnds.stop();
    } else {
        _noticeEnds.setSingleShot( true );
        _noticeEnds.disconnect( this );
        _noticeEnds.callOnTimeout( this, [this] { setNotice( QString() ); } );
        _noticeEnds.start( 3000 );
    }
    if (_notice == notice)
        return;
    _notice = notice;
    emit noticeChanged();
}

// A sentence heard goes after what stands before the cursor with one space between, as a person would type it:
// none at the start of the field, after a space, or before a mark that closes ('.', ',', '?', ')' ...). The field
// tells what stands before its cursor (Qt's own fields and a web page's both answer ImSurroundingText).
QString OpenVirtualKeyboardInputContext::spacedAfterField( const QString& text ) const
{
    auto item = imEnabledFocusItem();
    if (!item || text.isEmpty() || text.front().isSpace())
        return text;
    const QString around = item->inputMethodQuery( Qt::ImSurroundingText ).toString();
    const int cursor = item->inputMethodQuery( Qt::ImCursorPosition ).toInt();
    if (cursor <= 0 || cursor > around.size() || around.at( cursor - 1 ).isSpace())
        return text;
    static const QString closing = QStringLiteral( ".,;:!?)]}\u2026\u00bb\"'" );
    if (closing.contains( text.front() ))
        return text;
    return QLatin1Char( ' ' ) + text;
}

void OpenVirtualKeyboardInputContext::setHeard( const QString& heard )
{
    if (_heard == heard)
        return;
    _heard = heard;
    emit heardChanged();
}

void OpenVirtualKeyboardInputContext::handleKeyClicked( const QString& character )
{
    if (!_focusObject)
        return;

    QInputMethodEvent event;
    event.setCommitString( character );
    _wrote.start();
    QGuiApplication::sendEvent( _focusObject, &event );
}

void OpenVirtualKeyboardInputContext::onShiftLocked()
{
    if (_shiftLocked) {
        setShiftLocked( false );
        setShiftOn( false );
    } else if (_shiftOn) {
        setShiftLocked( true );
    } else {
        setShiftLocked( true );
        setShiftOn( true );
    }
}

void OpenVirtualKeyboardInputContext::informKeyboardCreated()
{
    _keyboardCreated = true;
}

void OpenVirtualKeyboardInputContext::setLayoutType( KeyboardLayoutType::Type layoutType )
{
    if (_layoutType == layoutType)
        return;

    _layoutType = layoutType;
    emit layoutTypeChanged();
}

void OpenVirtualKeyboardInputContext::setEnterKeyActionEnabled( bool enterActionEnabled )
{
    if (_enterKeyActionEnabled == enterActionEnabled)
        return;

    _enterKeyActionEnabled = enterActionEnabled;
    emit enterKeyActionEnabledChanged();
}

void OpenVirtualKeyboardInputContext::setEnterKeyAction( Qt::EnterKeyType type )
{
    if (_enterKeyAction == type)
        return;

    _enterKeyAction = type;
    emit enterKeyActionChanged();
}

void OpenVirtualKeyboardInputContext::setShiftEnabled( bool shiftEnabled )
{
    if (_shiftEnabled == shiftEnabled)
        return;

    _shiftEnabled = shiftEnabled;
    emit shiftEnabledChanged();
}

void OpenVirtualKeyboardInputContext::onFocusItemEnterKeyActionChanged()
{
    bool dummy;
    setEnterKeyAction( static_cast<Qt::EnterKeyType>(
        ovk::propertyValue<int>( _focusObject, "enterKeyAction", Qt::EnterKeyDefault, dummy )));
}

void OpenVirtualKeyboardInputContext::onFocusItemEnterKeyActionEnabledChanged()
{
    bool dummy;
    setEnterKeyActionEnabled(
                ovk::propertyValue( _focusObject, "enterKeyActionEnabled", true, dummy ));
}

void OpenVirtualKeyboardInputContext::onTextChanged()
{
    if (!_shiftLocked)
        setShiftOn( isShiftRequiredByAutoUppercase() );
}

void OpenVirtualKeyboardInputContext::show()
{
    if (!_allowed)
        return;
    _visible = true;
    _positioner->show();
    emitInputPanelVisibleChanged();
    emitKeyboardRectChanged();
}

void OpenVirtualKeyboardInputContext::updateEnterKeyAction()
{
    static QMetaObject::Connection enterKeyActionConnection{};
    static QMetaObject::Connection enterKeyActionEnabledConnection{};

    // as first try to discard connection to previously connected focus object
    QObject::disconnect( enterKeyActionConnection );
    QObject::disconnect( enterKeyActionEnabledConnection );

    auto item = imEnabledFocusItem();
    bool valid = false;
    setEnterKeyAction( static_cast<Qt::EnterKeyType>(
        ovk::propertyValue<int>( item, "enterKeyAction", Qt::EnterKeyDefault, valid )));

    if (valid)
        enterKeyActionConnection = connect( item,
                                            enterKeyActionChangedSignal( item ),
                                            this,
                                            enterKeyActionChangedSlot() );

    setEnterKeyActionEnabled( ovk::propertyValue( item, "enterKeyActionEnabled", true, valid ));

    if (valid)
        enterKeyActionEnabledConnection = connect( item,
                                                   enterKeyActionEnabledChangedSignal( item ),
                                                   this,
                                                   enterKeyActionEnabledChangedSlot() );
}

QMetaMethod
OpenVirtualKeyboardInputContext::enterKeyActionChangedSignal( QObject* object ) const
{
    if (!object)
        return QMetaMethod{};
    auto mo = object->metaObject();
    return mo->property( mo->indexOfProperty( "enterKeyAction" )).notifySignal();
}

QMetaMethod OpenVirtualKeyboardInputContext::enterKeyActionChangedSlot() const
{
    int index = metaObject()->indexOfMethod( "onFocusItemEnterKeyActionChanged()" );
    return metaObject()->method( index );
}

QMetaMethod
OpenVirtualKeyboardInputContext::enterKeyActionEnabledChangedSignal( QObject* object ) const
{
    if (!object)
        return QMetaMethod{};
    auto mo = object->metaObject();
    return mo->property( mo->indexOfProperty( "enterKeyActionEnabled" )).notifySignal();
}

QMetaMethod OpenVirtualKeyboardInputContext::enterKeyActionEnabledChangedSlot() const
{
    int index = metaObject()->indexOfMethod( "onFocusItemEnterKeyActionEnabledChanged()" );
    return metaObject()->method( index );
}

void OpenVirtualKeyboardInputContext::updateInputMethodHints()
{
    using namespace KeyboardLayoutType;

    Type layout = Alphabet;
    bool shiftOn = false;
    bool shiftLock = false;
    bool shiftEnabled = true;
    auto layoutSetter = qScopeGuard( [&, this] {
        setLayoutType( layout );
        setShiftOn( shiftOn );
        setShiftLocked( shiftLock );
        setShiftEnabled( shiftEnabled );
    });

    auto imEnabledItem = imEnabledFocusItem();
    if (!imEnabledItem) {
        _hints = 0;
        setSecret( false );
        return;
    }

    const int  hints       = imEnabledItem->inputMethodQuery( Qt::ImHints ).toInt();
    const auto layoutHints = static_cast<Type>( hints );
    _hints = hints;
    // a password, or anything that must not be kept (Qt 6's password field says ImhSensitiveData, not always
    // ImhHiddenText): no voice key, since what is said goes to a model elsewhere
    setSecret( hints & ( Qt::ImhHiddenText | Qt::ImhSensitiveData ));

    shiftOn      = layoutHints & ( Qt::ImhPreferUppercase | Qt::ImhUppercaseOnly );
    shiftLock    = layoutHints & Qt::ImhUppercaseOnly;
    shiftEnabled = !shiftLock;

    if (!shiftOn && isShiftRequiredByAutoUppercase( hints ))
        shiftOn = true;

    if ((layout = static_cast<Type>( layoutHints & Dial ))) return;
    if ((layout = static_cast<Type>( layoutHints & Digits ))) return;
    if ((layout = static_cast<Type>( layoutHints & Numbers ))) return;
    if (( layoutHints & Qt::ImhDate ) || ( layoutHints & Qt::ImhTime )) {
        layout = Symbols;
        return;
    }
    layout = Alphabet; // no match => let's go default
}

bool OpenVirtualKeyboardInputContext::isShiftRequiredByAutoUppercase() const
{
    if (!_focusObject)
        return false;

    auto imEnabledItem = imEnabledFocusItem();
    if (!imEnabledItem)
        return false;

    return isShiftRequiredByAutoUppercase( imEnabledItem->inputMethodQuery( Qt::ImHints ).toInt() );
}

bool OpenVirtualKeyboardInputContext::isShiftRequiredByAutoUppercase( int hints ) const
{
    if (hints & Qt::ImhNoAutoUppercase)
        return false;

    const auto text = _focusObject->property( "text" ).toString();

    if (!text.isEmpty() && !text.endsWith( ' ' ))
        return false;

    for (auto it = text.crbegin(); it != text.crend(); ++it) {
        if (*it == '.')
            return true;
        if (*it != ' ')
            return false;
    }

    return true;
}

QQuickItem* OpenVirtualKeyboardInputContext::imEnabledFocusItem() const
{
    if (!_focusObject)
        return nullptr;

    auto quickItem = qobject_cast<QQuickItem*>( _focusObject );
    if (!quickItem)
        return nullptr;

    if (!quickItem->inputMethodQuery( Qt::ImEnabled ).toBool())
        return nullptr;

    return quickItem;
}

void OpenVirtualKeyboardInputContext::loadKeyboard()
{
    _layoutsProvider.reset( new KeyboardLayoutsProvider );

    if (!_keyboardCreator) {
        _keyboardCreator.reset( new KeyboardCreator( _keyboardComponentUrl ));

        connect( _keyboardCreator.get(), &KeyboardCreator::created, this, [this] {
            _positioner->setKeyboardObject( _keyboardCreator->keyboardObject() );

            connect( _positioner.get(),
                     &InjectedKeyboardPositioner::animatingChanged,
                     this,
                     &OpenVirtualKeyboardInputContext::emitAnimatingChanged );
            connect( _keyboardCreator->keyPressInterceptor(),
                     &KeyPressInterceptor::keyClicked,
                     this,
                     &OpenVirtualKeyboardInputContext::onKeyClicked );
            connect( _keyboardCreator->keyPressInterceptor(),
                     &KeyPressInterceptor::keyRepeatClicked,
                     this,
                     &OpenVirtualKeyboardInputContext::onKeyClicked );
            connect( _keyboardCreator->keyPressInterceptor(),
                     &KeyPressInterceptor::alternativeSelected,
                     this,
                     &OpenVirtualKeyboardInputContext::onAlternativeSelected );
            connect( _keyboardCreator->keyPressInterceptor(),
                     &KeyPressInterceptor::shiftLocked,
                     this,
                     &OpenVirtualKeyboardInputContext::onShiftLocked );

            if (imEnabledFocusItem())
                show();
        } );
    }

    _keyboardCreator->createKeyboard();
}

void OpenVirtualKeyboardInputContext::handleEnter()
{
    if (!_focusObject)
        return;

    auto pressEvent = new QKeyEvent( QEvent::KeyPress, Qt::Key_Enter, Qt::NoModifier );
    QGuiApplication::postEvent( _focusObject, pressEvent );
    auto releaseEvent = new QKeyEvent( QEvent::KeyRelease, Qt::Key_Enter, Qt::NoModifier );
    QGuiApplication::postEvent( _focusObject, releaseEvent );
    if (!( _hints & Qt::ImhMultiLine )) // one line is done with it, and what it brings is not covered
    {
        hideInputPanel();
        _entered.start(); // a page asks for the keyboard again at each Enter
    }
}

void OpenVirtualKeyboardInputContext::handleShiftKey()
{
    if (_shiftOn) {
        if (isShiftDoubleClicked()) {
            setShiftLocked( !_shiftLocked );
            setShiftOn( _shiftLocked );
        } else {
            setShiftLocked( false );
            setShiftOn( false );
        }
    } else {
        setShiftOn( true );
        updateLastShiftClick();
    }
}

void OpenVirtualKeyboardInputContext::handleSymbolKey()
{
    if (_layoutType == KeyboardLayoutType::Symbols) {
        updateInputMethodHints();

        // If we resolved Symbols from hints, but Symbols
        // is already set, we force Alphabet
        if (_layoutType == KeyboardLayoutType::Symbols)
            setLayoutType( KeyboardLayoutType::Alphabet );
    } else {
        setLayoutType( KeyboardLayoutType::Symbols );
    }
}

void OpenVirtualKeyboardInputContext::handleBackspace()
{
    if (!_focusObject)
        return;

    QInputMethodEvent event;
    event.setCommitString( "", -1, 1 );
    QGuiApplication::sendEvent( _focusObject, &event );
}

qint64 OpenVirtualKeyboardInputContext::updateLastShiftClick() const
{
    static qint64 sLastClick = 0;
    quint64 lastClick = sLastClick;
    sLastClick = QDateTime::currentMSecsSinceEpoch();
    return lastClick;
}

bool OpenVirtualKeyboardInputContext::isShiftDoubleClicked() const
{
    auto lastClick = updateLastShiftClick();
    quint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    bool isDoubleClicked = (currentTime - lastClick) < 500;
    return isDoubleClicked;
}

AbstractPositioner* OpenVirtualKeyboardInputContext::createPositioner( bool inOwnWindow,
                                                                       bool noContentScroll ) const
{
    if (inOwnWindow)
        return new KeyboardWindowPositioner;
    return new InjectedKeyboardPositioner( noContentScroll );
}
