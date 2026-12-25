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
    title: "coverage-quest recorder"
    width: 720
    height: 560
    visible: true

    header: ToolBar {
        RowLayout {
            anchors.fill: parent

            ToolButton {
                objectName: "pauseButton"
                text: recorder.paused ? "Record" : "Pause"
                onClicked: recorder.paused = !recorder.paused
            }
            ToolButton {
                objectName: "waitForButton"
                text: "Wait for"
                onClicked: recorder.startPick("waitfor")
            }
            ToolButton {
                objectName: "expectButton"
                text: "Expect"
                onClicked: recorder.startPick("expect")
            }
            ToolButton {
                objectName: "shotButton"
                text: "Shot"
                onClicked: recorder.addShot()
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
                    placeholderText: "new file"
                    onAccepted: panel.newFile()
                }
                Button {
                    objectName: "newFileButton"
                    text: "New"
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
                        return "Click an item in the app for " + recorder.picking + "."
                    if (recorder.choices.length > 0)
                        return "Choose the condition:"
                    if (recorder.paused)
                        return "Paused: what you do in the app is not recorded."
                    return "Recording to " + recorder.file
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
                text: "Cancel"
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

                    Label {
                        Layout.preferredWidth: 28
                        horizontalAlignment: Text.AlignRight
                        text: row.index + 1
                    }
                    TextField {
                        objectName: "step " + row.index
                        Layout.fillWidth: true
                        text: row.modelData
                        onEditingFinished: {
                            if (text !== row.modelData)
                                recorder.setStep(row.index, text)
                        }
                    }
                    ToolButton {
                        objectName: "up " + row.index
                        text: "Up"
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

            RowLayout {
                Layout.fillWidth: true

                TextField {
                    id: newStep

                    objectName: "newStep"
                    Layout.fillWidth: true
                    placeholderText: "a step, for example: waitfor stack.depth === 2"
                    onAccepted: panel.addNewStep()
                }
                Button {
                    objectName: "addStepButton"
                    text: "Add"
                    onClicked: panel.addNewStep()
                }
            }
        }
    }
}
