// SPDX-License-Identifier: LGPL-2.1-or-later
// Zoom by pinch and by wheel: PinchHandler, PinchArea, a WheelHandler with Ctrl, and a Flickable that scrolls.
import QtQuick

Window {
    id: root

    property real wheelZoom: 1
    property real areaScale: 1

    width: 400
    height: 400
    visible: true

    Rectangle {
        id: handlerRect
        x: 50
        y: 50
        width: 100
        height: 100
        color: "steelblue"

        PinchHandler {
            id: pinchHandler
        }
    }

    Rectangle {
        x: 250
        y: 50
        width: 100
        height: 100
        color: "orange"

        PinchArea {
            anchors.fill: parent
            onPinchUpdated: pinch => root.areaScale = pinch.scale
        }
    }

    Rectangle {
        x: 50
        y: 250
        width: 100
        height: 100
        color: "seagreen"

        WheelHandler {
            acceptedModifiers: Qt.ControlModifier
            onWheel: event => root.wheelZoom *= event.angleDelta.y > 0 ? 1.25 : 0.8
        }
    }

    Flickable {
        id: flick
        x: 250
        y: 250
        width: 100
        height: 100
        clip: true
        contentHeight: 1000

        Rectangle {
            width: 100
            height: 1000
            color: "khaki"
        }
    }
}
