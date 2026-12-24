import QtQuick

Item {
    function compute(n) {
        return n * 3 // hit
    }

    function unused() {
        return 0 // miss
    }
}
