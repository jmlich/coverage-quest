import QtQuick
import CppTypes
import CppTypesLegacy

// C++ types in QML: properties, Q_INVOKABLE calls, enums and signals of C++ objects, a context property and a
// required property that setInitialProperties() sets.
Item {
    id: root

    required property string title // none
    property int titleLength: title.length // hit
    property int fromContext: backend.level * 2 // hit
    property int fromCpp: counter.value + 1 // hit
    property int changes: 0 // none
    property int ticks: legacy.ticks // hit

    function neverCalled() { // miss
        counter.add(1, Counter.Slow) // miss
    }

    Counter {
        id: counter
        value: 2 // none
        onValueChanged: root.changes++ // hit
        onFired: text => { // hit
            console.log("fired", text) // hit
        }
        onNeverFired: { // miss
            console.log("never fired") // miss
        }
    }

    LegacyCounter {
        id: legacy
        onTicked: console.log("ticked", ticks) // hit
    }

    Connections {
        target: backend // hit
        function onNotified(message) { // hit
            console.log("connections", message) // hit
        }
        function onNeverNotified() { // miss
            console.log("never notified") // miss
        }
    }

    Component.onCompleted: { // hit
        const sum = counter.add(3, Counter.Fast) // hit
        if (sum !== 32 || fromCpp !== 33 || changes !== 1) { // hit
            console.log("wrong values", sum, fromCpp, changes) // miss
        }
        legacy.tick() // hit
        backend.notify(title) // hit
        Qt.quit() // hit
    }
}
