/**
 *  MIT License
 *  See accompanying LICENSE file
 */
import QtQuick 2.12

// The voice key: a microphone, lit while the host hears for the field.
DefaultSpecialKeyDelegate {
    id: key
    readonly property bool on: parent.voiceOn
    readonly property color ink: parent.enabled ? "white" : "#4a4a4a" // faint: nobody would hear
    color: on ? "#c0392b" : parent.enabled ? parent.active ? Qt.lighter( "#212121", 1.1 ) : "#212121"
                                           : Qt.darker( "#212121", 1.2 )
    Rectangle { // the capsule
        id: capsule
        width: parent.height * 0.16; height: parent.height * 0.3; radius: width / 2
        color: key.ink
        anchors { horizontalCenter: parent.horizontalCenter; verticalCenter: parent.verticalCenter; verticalCenterOffset: -parent.height * 0.06 }
    }
    Rectangle { // its stand
        width: parent.height * 0.03; height: parent.height * 0.1; color: key.ink
        anchors { horizontalCenter: parent.horizontalCenter; top: capsule.bottom; topMargin: parent.height * 0.02 }
    }
}
