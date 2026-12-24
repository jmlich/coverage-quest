// Input handlers: without real input events their bodies never run, unless QML emits the signal itself.
// The "miss" lines here need real events from the steps runner.
import QtQuick

Window {
    id: root

    width: 100
    height: 100
    visible: true

    MouseArea {
        id: mouse
        anchors.fill: parent // hit: a binding to parent is code
        onClicked: (event) => {
            console.log("clicked", event) // hit
        }
        // MouseArea.pressed is also a property, so mouse.pressed(null) fails: "is not a function".
        onPressed: {
            console.log("pressed") // miss
        }
    }

    TapHandler {
        id: tap
        onTapped: (point, button) => {
            console.log("tapped") // hit
        }
        onLongPressed: console.log("long") // miss
    }

    DragHandler {
        id: drag
        onActiveChanged: console.log("drag", active) // hit
        onTranslationChanged: console.log("moved") // miss
    }

    Item {
        id: keys
        focus: true
        Keys.onPressed: (event) => {
            console.log("key", event ? event.key : "none") // hit
        }
        Keys.onReleased: (event) => {
            console.log("released", event.key) // miss
        }
    }

    Shortcut {
        id: shortcut
        sequence: "Ctrl+Q"
        onActivated: console.log("shortcut") // hit
    }

    Component.onCompleted: {
        mouse.clicked(null) // hit: the handler gets event = null
        // null cannot become a QEventPoint: Qt warns "Passing incompatible arguments to signals",
        // but the handler still runs.
        tap.tapped(null, Qt.LeftButton) // hit
        drag.activeChanged() // hit: a change signal can be emitted by hand
        keys.Keys.pressed(null) // hit: attached signals too
        shortcut.activated() // hit
        Qt.quit() // hit
    }
}
