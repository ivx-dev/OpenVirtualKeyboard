// A focused field for tst_voice: the keyboard is shown for it
import QtQuick
import QtQuick.Controls
import QtQuick.Window
Window {
    id: w; visible: true; width: 800; height: 480; color: "#202020"
    TextField { id: f; objectName: "field"; x: 20; y: 20; width: 760; placeholderText: "a field"; focus: true }
    Timer { interval: 800; running: true; onTriggered: { f.forceActiveFocus(); Qt.inputMethod.show() } }
}
