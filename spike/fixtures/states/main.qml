import QtQuick

Item {
    id: root

    property bool on: false
    property int size: 10
    property string log: ""

    width: 100
    height: 100

    Behavior on size {
        NumberAnimation { duration: 10 }
    }

    states: [
        State {
            name: "big"
            when: root.on // hit
            PropertyChanges {
                root.width: root.size * 20 // hit
            }
            StateChangeScript {
                script: root.log += "entered big" // hit
            }
        },
        State {
            name: "never"
            PropertyChanges {
                root.height: root.size * 1000 // miss
            }
        }
    ]

    transitions: Transition {
        to: "big"
        SequentialAnimation {
            ScriptAction {
                script: root.log += " transition" // hit
            }
        }
    }

    Timer {
        interval: 50
        running: true
        onTriggered: {
            root.size = 20 // hit
            Qt.callLater(Qt.quit) // hit
        }
    }

    Component.onCompleted: on = true // hit
}
