import QtQuick

// The same component for another platform: not in the qrc, never runs.
Item {
    property int presses: 0

    function press() {
        presses++ // miss
    }
}
