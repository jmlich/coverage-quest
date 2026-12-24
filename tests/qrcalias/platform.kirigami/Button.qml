import QtQuick

Item {
    property int presses: 0

    function press() {
        presses++ // hit
    }
}
