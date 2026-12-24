/**
 *  MIT License
 *  Copyright (c) Pavel Hromada
 *  See accompanying LICENSE file
 */

#ifndef OPENVIRTUALKEYBOARDINPUTCONTEXT_H
#define OPENVIRTUALKEYBOARDINPUTCONTEXT_H

#include <memory>
#include <qpa/qplatforminputcontext.h>
#include <QElapsedTimer>
#include <QSizeF>
#include <QPointer>
#include <QUrl>
#include "keyboardlayouttype.h"
#include "keyboardlayoutsprovider.h"

class QQuickItem;
#include <QStringList>
#include <QTimer>
class KeyboardCreator;
class Key;
class AbstractPositioner;

class OpenVirtualKeyboardInputContext : public QPlatformInputContext
{
    Q_OBJECT
    Q_PROPERTY(bool shiftOn READ shiftOn WRITE setShiftOn NOTIFY shiftOnChanged)
    Q_PROPERTY(bool voiceOn READ voiceOn WRITE setVoiceOn NOTIFY voiceOnChanged)
    // what is being heard and is not final yet: shown on the keyboard, never put into the field
    Q_PROPERTY(QString heard READ heard NOTIFY heardChanged)
    // What the application may say (README, "Its place"):
    Q_PROPERTY(QString notice READ notice WRITE setNotice NOTIFY noticeChanged)  // on the space bar, for 3 s
    Q_PROPERTY(bool allowed READ allowed WRITE setAllowed NOTIFY allowedChanged)
    Q_PROPERTY(bool voiceAllowed READ voiceAllowed WRITE setVoiceAllowed NOTIFY voiceEnabledChanged)
    Q_PROPERTY(bool voiceEnabled READ voiceEnabled NOTIFY voiceEnabledChanged)
    Q_PROPERTY(bool secret READ secret NOTIFY voiceEnabledChanged)  // a password, or data that must not be kept
    Q_PROPERTY(QSizeF room READ room WRITE setRoom NOTIFY roomChanged)
    Q_PROPERTY(bool shiftLocked READ shiftLocked WRITE setShiftLocked NOTIFY shiftLockedChanged)
    Q_PROPERTY(bool shiftEnabled READ shiftEnabled WRITE setShiftEnabled NOTIFY shiftEnabledChanged)
    Q_PROPERTY(KeyboardLayoutType::Type layoutType READ layoutType WRITE setLayoutType
               NOTIFY layoutTypeChanged)
    Q_PROPERTY(bool enterKeyActionEnabled READ enterKeyActionEnabled
               WRITE setEnterKeyActionEnabled NOTIFY enterKeyActionEnabledChanged)
    Q_PROPERTY(Qt::EnterKeyType enterKeyAction READ enterKeyAction WRITE setEnterKeyAction
               NOTIFY enterKeyActionChanged)
    Q_PROPERTY(KeyboardLayoutsProvider* layoutProvider READ layoutProvider
               NOTIFY layoutProviderChanged)
public:
    OpenVirtualKeyboardInputContext( const QStringList& params );
    ~OpenVirtualKeyboardInputContext() override;

    bool isValid() const override;
    void setFocusObject( QObject* object ) override;
    void update( Qt::InputMethodQueries queries ) override;
    QRectF keyboardRect() const override;
    bool isAnimating() const override;

    void showInputPanel() override;
    void hideInputPanel() override;
    bool isInputPanelVisible() const override;

    bool shiftOn() const;
    bool shiftLocked() const;
    bool shiftEnabled() const;
    KeyboardLayoutType::Type layoutType() const;
    bool enterKeyActionEnabled() const;
    Qt::EnterKeyType enterKeyAction() const;
    KeyboardLayoutsProvider* layoutProvider() const;

public:
    // The voice key: the host hears the person and gives the words for the focused field here: while they are
    // being heard as preedit (final false), then committed (final true). It never hears by itself.
    bool voiceOn() const { return _voiceOn; }
    QString heard() const { return _heard; }
    void setVoiceOn( bool on );
    QString notice() const { return _notice; }
    void setNotice( const QString& notice );
    Q_INVOKABLE void voiceText( const QString& text, bool final );

    // While it is not allowed it does not come up, and goes away.
    bool allowed() const { return _allowed; }
    void setAllowed( bool allowed );
    // The voice key: none for a field that hides what is typed, whatever the application says.
    bool voiceAllowed() const { return _voiceAllowed; }
    void setVoiceAllowed( bool allowed );
    bool voiceEnabled() const { return _voiceAllowed && !_secret; }
    bool secret() const { return _secret; }
    // How large it is, in the lower left corner of the window; empty: the window's width.
    QSizeF room() const { return _room; }
    void setRoom( const QSizeF& room );

signals:
    void voiceOnChanged();
    void heardChanged();
    void noticeChanged();
    void voiceRequested( bool on );
    void allowedChanged();
    void voiceEnabledChanged();
    void roomChanged();
    void shiftOnChanged();
    void shiftLockedChanged();
    void shiftEnabledChanged();
    void layoutTypeChanged();
    void enterKeyActionEnabledChanged();
    void enterKeyActionChanged();
    void layoutProviderChanged();

public slots:
    void setShiftOn( bool shiftOn );
    void setShiftLocked( bool shiftLocked );
    void setShiftEnabled( bool shiftEnabled );
    void onShiftLocked();
    void informKeyboardCreated();
    void setLayoutType( KeyboardLayoutType::Type layoutType );
    void setEnterKeyActionEnabled( bool enterActionEnabled );
    void setEnterKeyAction( Qt::EnterKeyType type );

private slots:
    void onFocusItemEnterKeyActionChanged();
    void onFocusItemEnterKeyActionEnabledChanged();
    void onTextChanged();

private:
    void show();
    void setHeard( const QString& heard );
    QString spacedAfterField( const QString& text ) const;
    void setSecret( bool secret );
    void onKeyClicked( Key* key );
    void onAlternativeSelected();
    void setupTextChangedListener();
    void updateEnterKeyAction();
    QMetaMethod enterKeyActionChangedSignal( QObject* object ) const;
    QMetaMethod enterKeyActionChangedSlot() const;
    QMetaMethod enterKeyActionEnabledChangedSignal( QObject* object ) const;
    QMetaMethod enterKeyActionEnabledChangedSlot() const;
    void updateInputMethodHints();
    bool isShiftRequiredByAutoUppercase() const;
    bool isShiftRequiredByAutoUppercase( int hints ) const;
    QQuickItem* imEnabledFocusItem() const;
    void loadKeyboard();
    void handleKeyClicked( const QString& character );
    void handleEnter();
    void handleShiftKey();
    void handleSymbolKey();
    void handleBackspace();
    qint64 updateLastShiftClick() const;
    bool isShiftDoubleClicked() const;
    AbstractPositioner* createPositioner( bool inOwnWindow, bool noContentScroll ) const;

    QUrl                                     _keyboardComponentUrl;
    std::unique_ptr<KeyboardLayoutsProvider> _layoutsProvider;
    std::unique_ptr<KeyboardCreator>         _keyboardCreator;
    std::unique_ptr<AbstractPositioner>      _positioner;
    QPointer<QObject>                        _focusObject           = nullptr;
    bool                                     _visible               = false;
    bool                                     _shiftOn               = false;
    bool                                     _shiftLocked           = false;
    bool                                     _shiftEnabled          = true;
    bool                                     _keyboardCreated       = false;
    KeyboardLayoutType::Type                 _layoutType            = KeyboardLayoutType::Alphabet;
    bool                                     _enterKeyActionEnabled = false;
    Qt::EnterKeyType                         _enterKeyAction        = Qt::EnterKeyDefault;
    bool _voiceOn = false;
    QString _notice;
    QTimer _noticeEnds;
    QString _heard;               // being heard, not final: on the keyboard only
    QElapsedTimer _wrote;         // when the keyboard last wrote into the field (a final, a key)
    static constexpr int WroteEcho = 500; // ms: a field's own report of what the keyboard wrote
    bool _allowed = true;
    bool _voiceAllowed = true;
    bool _secret = false;
    bool _asked = false; // the field wants the keyboard: it comes when it may
    QSizeF _room;
    int _hints = 0;
    QElapsedTimer _entered;
};

#endif // OPENVIRTUALKEYBOARDINPUTCONTEXT_H
