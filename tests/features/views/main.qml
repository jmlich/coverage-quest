// Views: ListView, GridView and TableView create delegates only for the rows that fit in the view.
import QtQuick
import Qt.labs.qmlmodels

Window {
    id: root

    width: 200
    height: 200
    visible: true

    ListModel {
        id: fruits
        ListElement { name: "apple"; price: 3 }
        ListElement { name: "pear"; price: 5 }
    }

    ListView {
        width: 100
        height: 100
        model: fruits // hit: a reference to an id is code
        delegate: Text {
            required property string name
            required property int price
            text: name + ": " + price * 2 // hit
        }
    }

    GridView {
        y: 100
        width: 100
        height: 20 // room for the first row of cells only
        cacheBuffer: 0 // no extra rows created outside the view
        cellWidth: 50
        cellHeight: 20
        model: 100
        delegate: Text {
            required property int index
            // Only the visible cells are created. Cells far below the view never exist, but this line is
            // shared by all cells, so it counts as hit once any cell runs it.
            text: index < 90 ? "cell " + index : farCell(index) // hit

            function farCell(i) {
                return "far " + i // miss: cell 90 and later are never created
            }
        }
    }

    TableView {
        x: 100
        width: 100
        height: 100
        model: TableModel {
            TableModelColumn { display: "name" }
            rows: [{ name: "row one" }, { name: "row two" }] // hit: a JS array literal is code
        }
        delegate: Text {
            required property string display
            text: display.toUpperCase() // hit
        }
    }

    ListView {
        width: 100
        height: 100
        model: 0 // an empty model creates no delegate
        delegate: Text {
            text: "never".repeat(2) // miss
        }
    }

    Timer {
        interval: 100
        running: true
        onTriggered: Qt.quit() // hit
    }
}
