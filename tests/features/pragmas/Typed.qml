// FunctionSignatureBehavior, NativeMethodBehavior and ValueTypeBehavior pragmas in one file.
pragma FunctionSignatureBehavior: Enforced
pragma NativeMethodBehavior: AcceptThisObject
pragma ValueTypeBehavior: Addressable
import QtQuick

QtObject {
    id: self
    objectName: "self"

    property var corner: Qt.point(3, 4) // hit
    property real cornerX: (corner as point).x // hit
    property bool isRect: corner instanceof rect // hit
    property QtObject other: QtObject { objectName: "other" }

    function half(value: int): real {
        return value / 2 // hit
    }

    function otherName(): string {
        let method = self.toString // hit
        return method.call(other) // hit
    }

    function neverTyped(text: string): string {
        return text.toUpperCase() // miss
    }
}
