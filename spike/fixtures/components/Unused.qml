import QtQuick

// Q13: no other file uses this type, so it never runs; its code lines must still be in the report, as missed.
Item {
    property int size: width * 2 // miss

    function reset() { // miss
        size = 0 // miss
    }
}
