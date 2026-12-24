// Animations: bound "to:" values, ColorAnimation, SequentialAnimation with ScriptAction and PauseAnimation,
// onFinished/onStopped handlers, and an animation that never runs.
import QtQuick

Item {
    id: root

    property real target: 10
    property real size: 0
    property color tint: "red"
    property string log: ""

    SequentialAnimation {
        id: sequence
        NumberAnimation {
            target: root // hit: an id reference is code
            property: "size"
            to: root.target * 2 // hit
            duration: 20
        }
        ColorAnimation {
            target: root // hit
            property: "tint"
            to: "blue"
            duration: 20
        }
        PauseAnimation { duration: 20 }
        ScriptAction {
            script: root.log += "script " // hit
        }
        onStopped: root.log += "stopped " // hit
        onFinished: {
            console.log(root.log, root.size, root.tint) // hit
            Qt.quit() // hit
        }
    }

    SequentialAnimation {
        id: never
        NumberAnimation {
            target: root // hit
            property: "size"
            // A binding runs when the object is created, even if the animation never starts.
            to: root.target * 100 // hit
            duration: 20
        }
        ScriptAction {
            script: root.log += "never " // miss
        }
        onFinished: console.log("never finished") // miss
    }

    Component.onCompleted: sequence.start() // hit
}
