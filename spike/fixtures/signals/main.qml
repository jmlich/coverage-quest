import QtQuick

Item {
    id: root

    signal plain()
    signal typed(name: string, count: int)
    signal neverEmitted()

    property int value: 0

    function onValueHelper(v) {
        console.log("helper", v) // hit
    }

    function neverConnected() {
        console.log("never") // miss
    }

    onPlain: console.log("plain") // hit
    onTyped: (name, count) => { // hit
        console.log(name, count) // hit
    }
    onNeverEmitted: {
        console.log("never emitted") // miss
    }
    onValueChanged: onValueHelper(value) // hit

    Connections {
        target: root
        function onTyped(name, count) {
            console.log("connections", name) // hit
        }
        function onNeverEmitted() {
            console.log("connections never") // miss
        }
    }

    Component.onCompleted: {
        root.plain.connect(() => { // hit
            console.log("connected arrow") // hit
        })
        plain() // hit
        typed("a", 1) // hit
        value = 3 // hit
        Qt.quit() // hit
    }

    Component.onDestruction: {
        console.log("destroyed") // hit
    }
}
