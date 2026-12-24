import QtQuick

Item {
    property int size: 1
    property int doubled: size * 2 // hit

    function grow() {
        size += 1 // hit
    }

    function shrink() {
        size -= 1 // miss
    }
}
