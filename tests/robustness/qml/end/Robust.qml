import QtQuick

// Never quits by itself: the test app decides how the process ends.
Item {
    property int total: 0

    function add(n) {
        total += n // hit
        return total // hit
    }

    function never() {
        return -1 // miss
    }

    Component.onCompleted: {
        add(1) // hit
        add(2) // hit
    }
}
