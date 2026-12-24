import QtQuick

Item {
    id: counter

    enum Mode {
        Up,
        Down
    }

    required property int start
    property int mode: Counter.Mode.Up
    property int value: start // hit

    function step() {
        if (mode === Counter.Mode.Up) { // hit
            value++ // hit
        } else {
            value-- // miss
        }
    }
}
