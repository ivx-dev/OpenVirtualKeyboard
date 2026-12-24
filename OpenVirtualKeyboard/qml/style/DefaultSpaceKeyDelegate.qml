/**
 *  MIT License
 *  Copyright (c) Pavel Hromada
 *  See accompanying LICENSE file
 */

import QtQuick 2.12
import QtQml 2.12
import OpenVirtualKeyboard 1.0

Rectangle {
    id: bg
    radius: parent.height * 0.08
    color: parent.active ? Qt.lighter( "#343434", 1.2 ) : "#343434"
    anchors {
        fill: parent
        margins: parent.height * 0.068
    }

    Icon {
        visible: !languageName.visible && !bg.hearing
        anchors {
            centerIn: bg
            verticalCenterOffset: bg.height * 0.2
        }
        size: bg.height * 0.3
        color: "white"
        name: 'myspace'
    }

    Text {
        id: languageName
        visible: !hearing && contentWidth < bg.width + 20
        anchors.centerIn: parent
        font.pixelSize: parent.height * 0.4
        color: "dimgray"
        text: Qt.locale( parent.parent.selectedLayout ).nativeLanguageName
    }

    // While the voice key is on: what is being heard, before it is final (it is never put into the field)
    // and for a moment what the application says to the person (notice)
    readonly property bool hearing: InputContext.voiceOn || InputContext.notice.length > 0
    Text {
        objectName: "ovk-heard"
        visible: bg.hearing
        anchors { fill: parent; leftMargin: bg.height * 0.3; rightMargin: bg.height * 0.3 }
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: contentWidth > width ? Text.AlignRight : Text.AlignHCenter
        clip: true
        font.pixelSize: parent.height * 0.36
        color: InputContext.heard.length || InputContext.notice.length ? "white" : "dimgray"
        text: InputContext.notice.length ? InputContext.notice
                                         : InputContext.heard.length ? InputContext.heard : qsTr( "listening…" )
    }
}
