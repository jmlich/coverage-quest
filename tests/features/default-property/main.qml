// Default properties: list<QtObject> and alias (Qt doc: "QML Object Attributes", default properties).
import QtQuick

Item {
    id: root

    property int base: 3

    Container {
        id: box
        QtObject {
            property int size: root.base * 2 // hit
        }
        QtObject {
            property int size: root.base + 1 // hit
        }
    }

    Panel {
        id: panel
        Rectangle {
            width: root.base * 10 // hit
            height: 5
        }
        Rectangle {
            visible: root.base > 100 // hit
            width: visible ? 1000 : 0 // hit
        }
    }

    Container {
        id: emptyBox
    }

    Component.onCompleted: {
        console.log("total", box.total, "rows", panel.rows, emptyBox.total) // hit
        Qt.quit() // hit
    }
}
