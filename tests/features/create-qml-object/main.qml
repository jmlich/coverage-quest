// Qt.createQmlObject() (Dynamic QML Object Creation from JavaScript): QML from a string has no source file, so it is
// not in the report, also when its URL names a real file.
import QtQuick

Item {
    id: root

    function never() {
        console.log("never") // miss
        return 1 // miss
    }

    // The code lines of this string are lines 9 and 10, as in never() above and in Other.qml.
    readonly property string text: "import QtQuick\n" + "\n".repeat(6) + "Item {\n"
        + "    property int b: Math.max(2, 3)\n" + "    Component.onCompleted: console.log(b)\n" + "}\n"

    Component.onCompleted: {
        Qt.createQmlObject(text, root) // hit
        Qt.createQmlObject(text, root, "snippet") // hit
        Qt.createQmlObject(text, root, "main.qml") // hit
        Qt.createQmlObject(text, root, "Other.qml") // hit
        Qt.quit() // hit
    }
}
