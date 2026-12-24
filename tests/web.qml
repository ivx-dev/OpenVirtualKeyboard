// A web page for tst_web
import QtQuick
import QtQuick.Window
import QtWebEngine
Window {
    visible: true; width: 800; height: 480; color: "#202020"
    WebEngineView { objectName: "web"; anchors.fill: parent; url: Qt.resolvedUrl("page.html") }
}
