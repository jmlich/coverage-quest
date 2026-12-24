import QtQuick

Item {
    id: root

    property int base: 1
    property int plain: 5
    readonly property int twice: base * 2 // hit
    property int conditional: base > 10 // hit
        ? 100
        : 0
    property int later: 0
    property int never: base > 100 ? neverCalled() : 0 // hit
    property alias aliased: inner.width
    property list<QtObject> objects: [
        QtObject {
            property int value: root.base + 1 // hit
        }
    ]

    function neverCalled() {
        return 1 // miss
    }

    width: base * 10 // hit
    height: { // hit
        let h = base * 20 // hit
        return h // hit
    }

    Item {
        id: inner
        width: root.width / 2 // hit
    }

    Binding {
        root.plain: root.base + 100 // hit
        when: root.base > 1 // hit
    }

    Component.onCompleted: {
        later = Qt.binding(() => base + 3) // hit
        base = 2 // hit
        Qt.quit() // hit
    }
}
