// Instantiator with onObjectAdded/onObjectRemoved, and a DelegateChooser where one choice is never used.
import QtQuick
import QtQml.Models

Item {
    id: root

    property int added: 0
    property int removed: 0

    Instantiator {
        id: maker
        model: 3
        delegate: QtObject {
            required property int index
            property string label: "object " + index // hit
        }
        onObjectAdded: (index, object) => { // hit
            root.added++ // hit
        }
        onObjectRemoved: (index, object) => { // hit
            root.removed++ // hit
        }
    }

    ListModel {
        id: shapes
        ListElement { kind: "circle" }
        ListElement { kind: "square" }
    }

    Repeater {
        model: shapes // hit
        delegate: DelegateChooser {
            role: "kind"
            DelegateChoice {
                roleValue: "circle"
                Item { property string tag: "round".toUpperCase() } // hit
            }
            DelegateChoice {
                roleValue: "square"
                Item { property string tag: "box".toUpperCase() } // hit
            }
            DelegateChoice {
                roleValue: "triangle" // no row has this kind
                Item { property string tag: "pointy".toUpperCase() } // miss
            }
        }
    }

    Component.onCompleted: {
        maker.model = 1 // hit: destroys the 3 objects, then makes 1 new
        console.log(root.added, root.removed) // hit
        Qt.quit() // hit
    }
}
