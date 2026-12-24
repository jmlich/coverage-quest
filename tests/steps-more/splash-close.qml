// SPDX-License-Identifier: LGPL-2.1-or-later
// Two top-level windows: a splash shows first and closes after 300 ms, then the main window shows. (A Window inside
// a Window would wait for its parent: then the splash could not show first.)
import QtQuick
import QtQuick.Window

QtObject {
    id: app

    property int clicks: 0

    property Window splash: Window {
        width: 200
        height: 100
        visible: true
        color: "orange"
    }

    property Window main: Window {
        width: 300
        height: 200
        visible: false
        color: "white"

        Rectangle {
            id: mainButton
            x: 10
            y: 10
            width: 100
            height: 40
            color: "steelblue"

            MouseArea {
                anchors.fill: parent
                onClicked: app.clicks++
            }
        }
    }

    property Timer timer: Timer {
        interval: 300
        running: true
        onTriggered: {
            app.splash.close()
            app.main.show()
        }
    }
}
