// Pragmas: ComponentBehavior here, the others in helper files (Qt doc: "Structure of a QML Document").
pragma ComponentBehavior: Bound
import QtQuick

Item {
    id: root

    property int factor: 10

    Repeater {
        id: repeater
        model: 2
        // Bound: the delegate gets model data only through required properties, outer ids are safe.
        delegate: Item {
            required property int index
            property int scaled: index * root.factor // hit
        }
    }

    ListReplace {
        id: replaced
    }

    Typed {
        id: typed
    }

    Translated {
        id: translated
    }

    Component.onCompleted: {
        console.log(repeater.count, replaced.count, typed.cornerX, typed.isRect) // hit
        console.log(typed.half(5), typed.otherName(), translated.greeting) // hit
        Qt.quit() // hit
    }
}
