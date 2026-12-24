// A panel that forwards its children to an inner Column with a default property alias.
import QtQuick

Item {
    default property alias content: column.data
    property int rows: column.children.length // hit

    Column {
        id: column
        spacing: rows > 5 ? 10 : 2 // hit
    }
}
