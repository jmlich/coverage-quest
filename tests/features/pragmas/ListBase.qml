// A base type with a list property; ListReplace.qml replaces the list, but this element is still created first.
import QtQml

QtObject {
    property list<QtObject> items: [
        QtObject {
            property int v: 100 + 1 // hit
        }
    ]
}
