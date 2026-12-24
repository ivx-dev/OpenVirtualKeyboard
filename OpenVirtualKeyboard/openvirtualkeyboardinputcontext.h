/**
 *  MIT License
 *  Copyright (c) Pavel Hromada
 *  See accompanying LICENSE file
 */

#ifndef OPENVIRTUALKEYBOARDINPUTCONTEXT_H
#define OPENVIRTUALKEYBOARDINPUTCONTEXT_H

#include <memory>
#include <qpa/qplatforminputcontext.h>
#include <QPointer>
#include <QUrl>
#include "keyboardlayouttype.h"
#include "keyboardlayoutsprovider.h"

class QQuickItem;
#include <QStringList>
class KeyboardCreator;
class Key;
class AbstractPositioner;

class OpenVirtualKeyboardInputContext : public QPlatformInputContext
{
    Q_OBJECT
    Q_PROPERTY(bool shiftOn READ shiftOn WRITE setShiftOn NOTIFY shiftOnChanged)
    Q_PROPERTY(bool voiceOn READ voiceOn WRITE setVoiceOn NOTIFY voiceOnChanged)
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
    void setVoiceOn( bool on );
    Q_INVOKABLE void voiceText( const QString& text, bool final );

signals:
    void voiceOnChanged();
    void voiceRequested( bool on );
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
};

#endif // OPENVIRTUALKEYBOARDINPUTCONTEXT_H
