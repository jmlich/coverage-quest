// SPDX-License-Identifier: LGPL-2.1-or-later
// The root item of a QQuickView.
import QtQuick

Rectangle {
    id: viewRoot

    property int clicks: 0

    width: 300
    height: 200
    color: "lavender"

    Rectangle {
        id: viewButton
        x: 100
        y: 80
        width: 100
        height: 40
        color: "purple"

        MouseArea {
            anchors.fill: parent
            onClicked: viewRoot.clicks++
        }
    }
}
