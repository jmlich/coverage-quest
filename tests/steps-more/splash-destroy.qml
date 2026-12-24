// SPDX-License-Identifier: LGPL-2.1-or-later
// A splash window, made with createObject, shows first; after 300 ms it is destroyed and the main window shows.
import QtQuick
import QtQuick.Window

QtObject {
    id: app

    property int clicks: 0
    property Window splash: null

    property Component splashComponent: Component {
        Window {
            width: 200
            height: 100
            visible: true
            color: "orange"
        }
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
            app.splash.destroy()
            app.main.show()
        }
    }

    Component.onCompleted: splash = splashComponent.createObject(null)
}
