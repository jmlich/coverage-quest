// SPDX-License-Identifier: LGPL-2.1-or-later
// A richer app for the steps: Qt Quick Controls, a StackView with two pages, a ListView and a Flickable.
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: root

    property int buttonClicks: 0
    property string accepted: ""
    property string dialogResult: ""
    property bool flicked: false

    width: 400
    height: 500
    visible: true
    title: "controls"

    header: ToolBar {
        Label {
            id: titleLabel
            anchors.centerIn: parent
            text: stack.currentItem ? stack.currentItem.title : ""
        }
    }

    StackView {
        id: stack
        anchors.fill: parent
        initialItem: firstPage
    }

    Component {
        id: firstPage

        Page {
            title: "first"

            Column {
                spacing: 6
                padding: 6

                Button {
                    id: plainButton
                    text: "Press"
                    onClicked: root.buttonClicks++
                }
                TextField {
                    id: nameField
                    objectName: "name field"
                    width: 200
                    placeholderText: "name"
                    onAccepted: root.accepted = text
                }
                CheckBox {
                    id: agree
                    text: "agree"
                }
                ComboBox {
                    id: fruit
                    width: 200
                    model: ["apple", "banana", "cherry"]
                }
                Button {
                    id: openDialog
                    text: "Dialog"
                    onClicked: dialog.open()
                }
                Button {
                    id: pushButton
                    text: "Next"
                    onClicked: stack.push(secondPage)
                }
                Panel {
                    id: panel
                }
                // zero size: not found by click
                Rectangle {
                    id: zeroSized
                    width: 0
                    height: 20
                }
                // invisible: not found by click
                Rectangle {
                    id: hiddenRect
                    width: 20
                    height: 20
                    visible: false
                }
            }

            Dialog {
                id: dialog
                objectName: "the dialog"
                anchors.centerIn: parent
                title: "Question"
                modal: true
                standardButtons: Dialog.Cancel
                onAccepted: root.dialogResult = "ok"
                onRejected: root.dialogResult = "cancel"

                footer: DialogButtonBox {
                    Button {
                        id: okButton
                        text: "OK"
                        DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                    }
                }

                Label {
                    id: dialogLabel
                    text: "Continue?"
                }
            }
        }
    }

    Component {
        id: secondPage

        Page {
            title: "second"

            ListView {
                id: list
                objectName: "list"
                width: parent.width
                height: 200
                clip: true
                model: 100
                delegate: ItemDelegate {
                    id: row
                    objectName: "row " + index
                    width: ListView.view.width
                    height: 40
                    text: "Row " + index
                }
            }

            Flickable {
                id: flick
                objectName: "flick"
                y: 210
                width: parent.width
                height: 150
                clip: true
                contentWidth: 1000
                contentHeight: 1000
                onMovementEnded: root.flicked = true

                Rectangle {
                    width: 1000
                    height: 1000
                    gradient: Gradient {
                        GradientStop { position: 0; color: "white" }
                        GradientStop { position: 1; color: "darkred" }
                    }
                }
            }

            Button {
                id: backButton
                y: 370
                text: "Back"
                onClicked: stack.pop()
            }
        }
    }
}
