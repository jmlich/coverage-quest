import QtQuick

Item {
    id: root

    component Badge: Item {
        property string label
        property string shown: "[" + label + "]" // hit
    }

    component NeverUsed: Item {
        property string text: "x".repeat(3) // miss
    }

    Counter {
        id: first
        start: 10
        Component.onCompleted: step() // hit
    }

    Badge {
        label: "one"
    }

    Repeater {
        model: 3
        delegate: Item {
            required property int index
            property int doubled: index * 2 // hit
        }
    }

    Loader {
        active: true
        sourceComponent: Badge {
            label: "loaded".toUpperCase() // hit
        }
    }

    Loader {
        active: false
        sourceComponent: Badge {
            label: "not loaded".toUpperCase() // miss
        }
    }

    Component {
        id: dynamic
        Counter {
            start: 1
        }
    }

    Component.onCompleted: {
        let made = dynamic.createObject(root, { start: 5 }) // hit
        made.step() // hit
        Qt.quit() // hit
    }
}
