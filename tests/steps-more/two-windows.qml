// SPDX-License-Identifier: LGPL-2.1-or-later
// Two top-level windows shown at the start.
import QtQuick

QtObject {
    id: app

    property int firstClicks: 0
    property int secondClicks: 0

    property Window first: Window {
        width: 200
        height: 100
        visible: true
        color: "orange"

        Rectangle {
            id: firstButton
            width: 50
            height: 50
            MouseArea {
                anchors.fill: parent
                onClicked: app.firstClicks++
            }
        }
    }

    property Window second: Window {
        width: 300
        height: 200
        visible: true
        color: "teal"

        Rectangle {
            id: secondButton
            width: 50
            height: 50
            MouseArea {
                anchors.fill: parent
                onClicked: app.secondClicks++
            }
        }
    }
}
