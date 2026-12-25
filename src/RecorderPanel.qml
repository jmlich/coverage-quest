// SPDX-License-Identifier: LGPL-2.1-or-later
// The window of coverage-quest --record: the steps files of the folder, the steps of the open one to edit, and
// buttons for the steps that a click in the app cannot record. recorder is the StepRecorder.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: panel

    function newFile() {
        if (newFileName.text.trim() !== "") {
            recorder.openFile(newFileName.text)
            newFileName.clear()
        }
    }

    function addNewStep() {
        if (newStep.text.trim() !== "") {
            recorder.add(newStep.text.trim())
            newStep.clear()
        }
    }

    objectName: "coverage-quest recorder"
    title: qsTr("coverage-quest recorder")
    width: 860
    height: 560
    visible: true

    header: ToolBar {
        RowLayout {
            anchors.fill: parent

            ToolButton {
                objectName: "pauseButton"
                text: recorder.paused ? qsTr("Record") : qsTr("Pause")
                onClicked: recorder.paused = !recorder.paused
            }
            ToolButton {
                objectName: "waitForButton"
                text: qsTr("Wait for")
                onClicked: recorder.startPick("waitfor")
            }
            ToolButton {
                objectName: "expectButton"
                text: qsTr("Expect")
                onClicked: recorder.startPick("expect")
            }
            ToolButton {
                objectName: "shotButton"
                text: qsTr("Shot")
                onClicked: recorder.addShot()
            }
            ToolSeparator {
            }
            ToolButton {
                objectName: "stepButton"
                text: qsTr("Step")
                enabled: !recorder.playing && recorder.nextStep < recorder.steps.length
                onClicked: recorder.runNext()
            }
            ToolButton {
                objectName: "runAllButton"
                text: qsTr("Run all")
                enabled: !recorder.playing && recorder.nextStep < recorder.steps.length
                onClicked: recorder.runTo(recorder.steps.length - 1)
            }
            ToolButton {
                objectName: "stopButton"
                text: qsTr("Stop")
                enabled: recorder.playing
                onClicked: recorder.stop()
            }
            Item {
                Layout.fillWidth: true
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 6
        spacing: 6

        // The steps files of the folder: one file is one test scenario
        ColumnLayout {
            Layout.preferredWidth: 190
            Layout.maximumWidth: 190
            Layout.fillHeight: true

            ListView {
                id: fileList

                objectName: "fileList"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: recorder.files
                delegate: ItemDelegate {
                    required property int index
                    required property string modelData

                    objectName: "file " + modelData
                    width: ListView.view.width
                    text: modelData
                    highlighted: recorder.file.endsWith("/" + modelData)
                    onClicked: recorder.openFile(modelData)
                }
            }
            RowLayout {
                Layout.fillWidth: true

                TextField {
                    id: newFileName

                    objectName: "newFileName"
                    Layout.fillWidth: true
                    placeholderText: qsTr("new file")
                    onAccepted: panel.newFile()
                }
                Button {
                    objectName: "newFileButton"
                    text: qsTr("New")
                    onClicked: panel.newFile()
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Label {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                text: {
                    if (recorder.picking !== "")
                        return qsTr("Click an item in the app for %1.").arg(recorder.picking)
                    if (recorder.choices.length > 0)
                        return qsTr("Choose the condition:")
                    if (recorder.paused)
                        return qsTr("Paused: what you do in the app is not recorded.")
                    return qsTr("Recording to %1").arg(recorder.file)
                }
            }

            // The conditions of the picked item; a click adds one as a step
            ListView {
                id: choiceList

                objectName: "choiceList"
                visible: recorder.choices.length > 0
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: recorder.choices
                delegate: ItemDelegate {
                    required property int index
                    required property string modelData

                    objectName: "choice " + index
                    width: ListView.view.width
                    text: modelData
                    onClicked: recorder.choose(index)
                }
            }

            Button {
                objectName: "cancelButton"
                visible: recorder.picking !== "" || recorder.choices.length > 0
                text: qsTr("Cancel")
                onClicked: recorder.cancelPick()
            }

            ListView {
                id: stepList

                objectName: "stepList"
                visible: !choiceList.visible
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                model: recorder.steps
                onCountChanged: positionViewAtEnd()
                delegate: RowLayout {
                    id: row

                    required property int index
                    required property string modelData

                    width: ListView.view.width

                    // The number; a click makes the step the next one to run. The arrow marks the next step.
                    Label {
                        objectName: "number " + row.index
                        Layout.preferredWidth: 40
                        horizontalAlignment: Text.AlignRight
                        text: (row.index === recorder.nextStep ? "\u25b8 " : "") + (row.index + 1)
                        font.bold: row.index === recorder.nextStep

                        MouseArea {
                            anchors.fill: parent
                            onClicked: recorder.setNextStep(row.index)
                        }
                    }
                    // The result of the replay: green passed, red failed, yellow runs, none not run
                    Rectangle {
                        property string result: recorder.results[row.index] ?? ""

                        objectName: "result " + row.index
                        Layout.preferredWidth: 10
                        Layout.preferredHeight: 10
                        radius: 5
                        color: {
                            if (result === "")
                                return "transparent"
                            if (result === "ok")
                                return "limegreen"
                            if (result === "running")
                                return "gold"
                            return "red"
                        }
                    }
                    TextField {
                        objectName: "step " + row.index
                        Layout.fillWidth: true
                        text: row.modelData
                        // the start of a long step, not its end
                        Component.onCompleted: cursorPosition = 0
                        onEditingFinished: {
                            if (text !== row.modelData)
                                recorder.setStep(row.index, text)
                        }
                    }
                    ToolButton {
                        objectName: "run " + row.index
                        text: qsTr("Run")
                        enabled: !recorder.playing && row.index >= recorder.nextStep
                        onClicked: recorder.runTo(row.index)
                    }
                    ToolButton {
                        objectName: "up " + row.index
                        text: qsTr("Up")
                        enabled: row.index > 0
                        onClicked: recorder.moveStep(row.index, row.index - 1)
                    }
                    ToolButton {
                        objectName: "insert " + row.index
                        text: "+"
                        onClicked: recorder.insertStep(row.index + 1, "")
                    }
                    ToolButton {
                        objectName: "remove " + row.index
                        text: "-"
                        onClicked: recorder.removeStep(row.index)
                    }
                }
            }

            Label {
                readonly property string result: recorder.results[recorder.nextStep] ?? ""

                objectName: "failure"
                Layout.fillWidth: true
                visible: text !== ""
                wrapMode: Text.Wrap
                color: "red"
                text: result !== "" && result !== "ok" && result !== "running"
                      ? qsTr("Step %1 failed: %2").arg(recorder.nextStep + 1).arg(result) : ""
            }

            RowLayout {
                Layout.fillWidth: true

                TextField {
                    id: newStep

                    objectName: "newStep"
                    Layout.fillWidth: true
                    placeholderText: qsTr("a step, for example: waitfor stack.depth === 2")
                    onAccepted: panel.addNewStep()
                }
                Button {
                    objectName: "addStepButton"
                    text: qsTr("Add")
                    onClicked: panel.addNewStep()
                }
            }
        }
    }
}
