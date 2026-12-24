// SPDX-License-Identifier: LGPL-2.1-or-later
// Items for the lookup of click and __steps.item(): ids in other files and in delegates, names with spaces,
// invisible and zero-size items, a popup, a scrolled list.
import QtQuick
import QtQuick.Controls

Window {
    id: root

    property int rowClicked: -1
    property int spaceClicks: 0

    width: 400
    height: 400
    visible: true

    Panel {
        id: panel
        x: 10
        y: 10
    }

    ListView {
        id: list
        x: 10
        y: 70
        width: 200
        height: 120
        clip: true
        model: 50
        delegate: Rectangle {
            id: row
            width: ListView.view.width
            height: 30
            color: index % 2 ? "white" : "lightgray"

            Text {
                id: rowLabel
                text: "Row " + index
            }

            MouseArea {
                anchors.fill: parent
                onClicked: root.rowClicked = index
            }
        }
    }

    Rectangle {
        objectName: "name with  spaces"
        x: 220
        y: 10
        width: 60
        height: 30
        color: "teal"

        MouseArea {
            anchors.fill: parent
            onClicked: root.spaceClicks++
        }
    }

    // ids of invisible items and of items with no size are not found
    Rectangle {
        id: hiddenItem
        x: 220
        y: 50
        width: 20
        height: 20
        visible: false
    }
    Item {
        id: hiddenParent
        visible: false

        Rectangle {
            id: childOfHidden
            width: 20
            height: 20
        }
    }
    Rectangle {
        id: zeroWidth
        x: 220
        y: 80
        width: 0
        height: 20
    }
    Rectangle {
        id: zeroHeight
        x: 220
        y: 80
        width: 20
        height: 0
    }
    // an item with no size whose child has a size: the child is found
    Item {
        id: zeroContainer
        x: 300
        y: 10

        Rectangle {
            id: childOfZero
            width: 20
            height: 20
        }
    }
    // the same name twice: the first in tree order wins
    Rectangle {
        objectName: "twice"
        property int which: 1
        x: 300
        y: 50
        width: 10
        height: 10
    }
    Rectangle {
        objectName: "twice"
        property int which: 2
        x: 320
        y: 50
        width: 10
        height: 10
    }

    Popup {
        id: popup
        objectName: "the popup"
        x: 220
        y: 200
        width: 150
        height: 100

        Rectangle {
            id: popupContent
            anchors.fill: parent
            color: "gold"
        }
    }
}
