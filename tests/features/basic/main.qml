import QtQuick

Item {
    id: root

    property int counter: 0
    property int doubled: counter * 2 // hit

    function unused() {
        return 42 // miss
    }

    function add(a, b) {
        let sum = a + b // hit
        if (sum > 100) {
            return 100 // miss
        }
        return sum // hit
    }

    onCounterChanged: {
        console.log("counter", counter) // hit
    }

    Component.onCompleted: {
        counter = add(1, 2) // hit
        Qt.quit() // hit
    }
}
