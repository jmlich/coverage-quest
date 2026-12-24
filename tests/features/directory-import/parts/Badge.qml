// A type found through the directory import "parts" (no qmldir needed).
import QtQuick

Item {
    property string label
    property string shown: "[" + label + "]" // hit

    function highlight() {
        return "*" + shown + "*" // miss
    }
}
