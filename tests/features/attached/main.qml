// Attached properties and attached signal handlers (Qt doc: "QML Object Attributes", attached properties).
import QtQuick

Window {
    id: root

    property int added: 0
    property int currentCount: 0

    width: 100
    height: 300
    visible: true

    ListModel {
        id: fruits
        ListElement { name: "apple" }
    }

    ListView {
        id: list
        anchors.fill: parent // hit
        model: fruits // hit
        currentIndex: 0
        delegate: Text {
            id: row
            required property string name
            text: name // hit
            color: ListView.isCurrentItem ? "red" : "black" // hit
            ListView.onAdd: root.added++ // hit
            ListView.onRemove: console.log("removed", row.name) // miss
            // ListView.view is the attached view; isCurrentItem is still false at this point
            Component.onCompleted: root.currentCount = ListView.view.count // hit
        }
    }

    Item {
        focus: true
        Keys.onPressed: (event) => { // miss
            console.log("key", event.key) // miss
        }
        Component.onCompleted: console.log("child completed") // hit
    }

    Timer {
        interval: 20
        running: true
        onTriggered: {
            console.log("added", root.added, "current", root.currentCount) // hit
            Qt.quit() // hit
        }
    }

    Component.onCompleted: fruits.append({ name: "pear" }) // hit
}
