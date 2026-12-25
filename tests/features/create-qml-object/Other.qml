// Never loaded: main.qml makes objects from a string with the URL of this file.
import QtQuick

Item {
    property int size: 1

    function never() {
        size += 1 // miss
        console.log("never", size) // miss
        return size // miss
    }
}
