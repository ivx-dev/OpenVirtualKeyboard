/**
 *  MIT License
 *  Copyright (c) Pavel Hromada
 *  See accompanying LICENSE file
 */

import QtQuick 2.0
import QtQuick.Window 2.12
import QtQuick.Controls 2.5
import QtQuick.Templates 2.12 as T

T.Popup {
    id: popup

    // In two columns over the keys, so that all of them are seen on a low screen too.
    readonly property real row: parent.height * 0.86
    readonly property int rows: Math.ceil(parent.languagesModel.length / 2)

    width: parent.height * 9
    y: parent.height - height
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding)
    margins: 0
    verticalPadding: 3

    enter: Transition {
        NumberAnimation { property: "scale"; from: 0.9; to: 1.0; easing.type: Easing.OutQuint; duration: 220 }
        NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; easing.type: Easing.OutCubic; duration: 150 }
    }

    exit: Transition {
        NumberAnimation { property: "scale"; from: 1.0; to: 0.9; easing.type: Easing.OutQuint; duration: 220 }
        NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; easing.type: Easing.OutCubic; duration: 150 }
    }

    background: Rectangle {
        width: popup.width
        implicitHeight: 40
        radius: 3
        color: "#2b2b2b"
        border.width: 1
        border.color: "#555"
    }

    contentItem: GridView {
        width: popup.width
        implicitHeight: popup.rows * popup.row
        cellWidth: width / 2
        cellHeight: popup.row
        flow: GridView.FlowLeftToRight
        model: popup.parent.languagesModel
        interactive: false
        clip: true
        delegate: T.ItemDelegate {
            id: item
            width: popup.width / 2
            height: popup.row
            leftPadding: 12
            leftInset: 1
            rightInset: 1

            contentItem: Text {
                height: parent.height
                verticalAlignment: Text.AlignVCenter
                text: Qt.locale( modelData ).nativeLanguageName.length > 0
                      ? Qt.locale( modelData ).nativeLanguageName
                      : modelData
                font.pixelSize: popup.parent.height * 0.36
                color: "white"
            }

            background: Rectangle {
                width: parent.width
                height: parent.height
                visible: item.down || index === popup.parent.selectedLanguageIndex
                color: item.down
                       ? "#555"
                       : index === popup.parent.selectedLanguageIndex
                         ? "#444"
                         : "transparent"
            }
            onClicked: {
                popup.parent.selectedLanguageIndex = index
                popup.close()
            }
        }
    }
}

