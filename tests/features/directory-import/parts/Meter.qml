// A type used with the qualified import "parts" as P.
import QtQuick

Item {
    property int value: 0
    property bool full: value >= 100 // hit

    function percent() {
        return value + "%" // hit
    }
}
