// Name resolution: parent, outer ids, root properties and shadowing (Qt doc: "Scope and Naming Resolution").
import QtQuick

Item {
    id: root

    property int size: 10
    property string title: "root"

    width: size * 2 // hit

    Item {
        id: outer
        property int depth: 1
        width: parent.width / 2 // hit

        Item {
            id: inner
            // "size" is not a property of inner or outer, so it resolves to the root object.
            width: size + outer.depth // hit
            height: parent.width // hit
        }
    }

    component Card: Item {
        // A property named like an outer id: inside Card, "outer" means this property, not the item.
        property string outer: "shadow"
        property string text: outer + " " + root.title // hit
    }

    Card {
        id: card
    }

    function lookUp(title) {
        // The parameter shadows the root property "title".
        return title + "/" + root.title // hit
    }

    function unusedLookUp() {
        return inner.width + outer.depth // miss
    }

    Component.onCompleted: {
        let size = 99 // hit
        console.log(size, root.size, inner.width, card.text, lookUp("arg")) // hit
        Qt.quit() // hit
    }
}
