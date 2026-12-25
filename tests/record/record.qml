// SPDX-License-Identifier: LGPL-2.1-or-later
// An app to record: named and unnamed items, two items with the same id, a text field, a long press, a drag, a pinch
// and Ctrl+wheel.
import QtQuick
import QtQuick.Controls

Window {
    id: root

    property int count: 0
    property bool tapped: false
    property bool cell0: false
    property bool cell1: false
    property real wideX: -1
    property string accepted: ""
    property bool held: false
    property int wheelTurns: 0

    width: 400
    height: 420
    visible: true

    Button {
        id: addButton
        x: 10
        y: 10
        width: 100
        height: 40
        text: "Add"
        onClicked: root.count++
    }

    // no name: a tap
    Rectangle {
        x: 120
        y: 10
        width: 60
        height: 40
        color: "lightblue"

        TapHandler {
            onTapped: root.tapped = true
        }
    }

    // the same id twice: click finds only the first one, so the second one is a tap
    Repeater {
        model: 2

        Rectangle {
            id: cell
            x: 10 + index * 60
            y: 60
            width: 50
            height: 40
            color: "khaki"

            MouseArea {
                anchors.fill: parent
                onClicked: root["cell" + index] = true
            }
        }
    }

    // a press near the edge is a tap: click would click the middle
    Rectangle {
        id: wide
        x: 130
        y: 60
        width: 260
        height: 40
        color: "lightgreen"

        MouseArea {
            anchors.fill: parent
            onClicked: mouse => root.wideX = mouse.x
        }
    }

    TextField {
        id: nameField
        x: 10
        y: 110
        width: 200
        height: 40
        onAccepted: root.accepted = text
    }

    MouseArea {
        id: holdArea
        x: 220
        y: 110
        width: 80
        height: 40
        onPressAndHold: root.held = true
    }

    Flickable {
        id: flick
        x: 10
        y: 160
        width: 380
        height: 130
        clip: true
        contentHeight: 1000

        Rectangle {
            width: 380
            height: 1000
            gradient: Gradient {
                GradientStop { position: 0; color: "white" }
                GradientStop { position: 1; color: "darkred" }
            }
        }
    }

    Rectangle {
        id: pinchRect
        x: 10
        y: 300
        width: 180
        height: 100
        color: "steelblue"

        PinchHandler {
        }
    }

    Rectangle {
        x: 210
        y: 300
        width: 180
        height: 100
        color: "seagreen"

        WheelHandler {
            acceptedModifiers: Qt.ControlModifier
            onWheel: event => root.wheelTurns += event.angleDelta.y / 120
        }
    }
}
