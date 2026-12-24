import QtQuick

// Enums in bindings. A binding to one enum value is a constant: Qt never runs it, so it is not counted. QML
// enumerations of a document are in components/Counter.qml. See "QML Enumerations" in the Qt documentation.
Text {
    id: root

    property bool large: false
    property int size: root.large ? Text.AlignRight : Text.AlignLeft // hit
    property int plain: Text.AlignLeft // none
    horizontalAlignment: Text.AlignHCenter // none
    verticalAlignment: large ? Text.AlignTop : Text.AlignBottom // hit
    font.capitalization: Font.AllUppercase // none
    property int flags: Qt.AlignLeft | Qt.AlignTop // hit

    function sizeName(value) {
        if (value === Text.AlignRight) { // hit
            return "large" // miss
        }
        return "small" // hit
    }

    Component.onCompleted: {
        console.log(sizeName(size)) // hit
        Qt.quit() // hit
    }
}
