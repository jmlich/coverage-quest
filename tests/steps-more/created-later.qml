// SPDX-License-Identifier: LGPL-2.1-or-later
// No window at the start: a Window made from a string with Qt.createQmlObject() shows after 300 ms.
import QtQuick

QtObject {
    id: app

    property int clicks: 0
    property var window: null

    property Timer timer: Timer {
        interval: 300
        running: true
        onTriggered: app.window = Qt.createQmlObject(`
            import QtQuick
            Window {
                id: lateWindow
                width: 300
                height: 200
                visible: true
                color: "lightgreen"
                Rectangle {
                    id: lateButton
                    width: 100
                    height: 40
                    color: "darkgreen"
                    MouseArea {
                        anchors.fill: parent
                        onClicked: app.clicks++
                    }
                }
            }`, app, "created-later")
    }
}
