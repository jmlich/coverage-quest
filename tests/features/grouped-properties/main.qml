// Grouped property bindings: font { ... }, anchors.margins (Qt doc: "QML Object Attributes", grouped properties).
import QtQuick

Item {
    id: root

    property int base: 4
    property bool large: false

    width: 200
    height: 100

    Text {
        id: label
        text: "grouped"
        font {
            pixelSize: root.base * 3 // hit
            bold: root.base > 2 // hit
            family: "Sans"
        }
        font.italic: root.large ? !label.font.bold : false // hit
    }

    Rectangle {
        anchors.fill: parent // hit
        anchors.margins: root.base * 2 // hit
        anchors.leftMargin: root.large ? root.base * 10 : root.base // hit
        border {
            width: root.base / 2 // hit
            color: "red"
        }
    }

    Item {
        visible: false
        anchors {
            top: parent.top // hit
            topMargin: extraMargin() // hit
        }
    }

    function extraMargin() {
        return root.large ? 1 : 0 // hit
    }

    function unused() {
        return label.font.pixelSize + 1 // miss
    }

    Component.onCompleted: {
        root.base = 6 // hit
        Qt.quit() // hit
    }
}
