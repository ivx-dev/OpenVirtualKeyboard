// Fields for tst_voice: the keyboard is shown for the first; a second field, and one that hides what is typed
import QtQuick
import QtQuick.Controls
import QtQuick.Window
Window {
    id: w; visible: true; width: 800; height: 480; color: "#202020"
    TextField { id: f; objectName: "field"; x: 20; y: 20; width: 370; placeholderText: "a field"; focus: true }
    TextField { objectName: "field2"; x: 410; y: 20; width: 370; placeholderText: "another" }
    TextField { objectName: "secret"; x: 20; y: 70; width: 370; placeholderText: "a password"; echoMode: TextInput.Password }
    Timer { interval: 800; running: true; onTriggered: { f.forceActiveFocus(); Qt.inputMethod.show() } }
}
