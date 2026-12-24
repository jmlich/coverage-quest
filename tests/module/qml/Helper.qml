import QtQuick

// A second type of the module that Main.qml never uses: it must show 0 %.
Item {
    function twice(a: int): int {
        return a * 2 // miss
    }
}
