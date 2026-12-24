// Type annotations, "as" casts and instanceof (Type annotations and assertions, ValueTypeBehavior pragma)
pragma ValueTypeBehavior: Addressable, Assertable
import QtQuick

Item {
    id: root

    property var anything: Qt.rect(0, 0, 8, 4) // hit
    property QtObject holder: Rectangle {
        color: "red"
    }

    function area(r: rect): real {
        return r.width * r.height // hit
    }

    function asRectangle(o: QtObject): Rectangle {
        return o as Rectangle // hit
    }

    function kind(o: QtObject): string {
        if (o instanceof Rectangle) // hit
            return "rectangle" // hit
        if (o instanceof Item) // miss
            return "item" // miss
        return "object" // miss
    }

    function widthOf(v): real {
        const r = v as rect // hit
        if (r === undefined) // hit
            return -1 // hit
        return r.width // hit
    }

    function unused(o: QtObject): Item {
        return o as Item // miss
    }

    Component.onCompleted: {
        console.log(area(anything as rect)) // hit
        const shape = asRectangle(holder) // hit
        console.log(shape.color, kind(holder)) // hit
        console.log(asRectangle(root) === null) // hit
        console.log(widthOf(anything), widthOf("text")) // hit
        Qt.quit() // hit
    }
}
