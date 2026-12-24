import QtQuick
import QtQuick.Controls
import Example 1.0
import "format.js" as Format

Item {
    id: view

    property alias limit: counter.limit
    readonly property alias value: counter.value
    readonly property string label: Format.progress(counter.value, counter.limit)

    Counter {
        id: counter
    }

    Column {
        anchors.centerIn: parent
        spacing: 8

        Label {
            objectName: "valueLabel"
            text: view.label
        }

        Button {
            objectName: "incrementButton"
            text: qsTr("Add")
            onClicked: {
                if (!counter.increment()) {
                    resetButton.forceActiveFocus()
                }
            }
        }

        // Not tested on purpose: the coverage report shows this handler and Counter::decrement() as missed.
        Button {
            objectName: "removeButton"
            text: qsTr("Remove")
            onClicked: {
                if (!counter.decrement()) {
                    console.log(Format.emptyMessage())
                }
            }
        }

        Button {
            id: resetButton
            objectName: "resetButton"
            text: qsTr("Reset")
            enabled: counter.value > 0
            onClicked: counter.reset()
        }
    }
}
