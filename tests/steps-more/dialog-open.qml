// SPDX-License-Identifier: LGPL-2.1-or-later
// A modal Dialog of Qt Quick Controls and a MessageDialog of Qt Quick Dialogs, opened by the steps.
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

ApplicationWindow {
    id: root

    width: 300
    height: 200
    visible: true

    Dialog {
        id: dialog
        modal: true
        title: "modal"
        standardButtons: Dialog.Ok
    }

    MessageDialog {
        id: message
        text: "message"
        buttons: MessageDialog.Ok
    }

    onClosing: close => close.accepted = false
}
