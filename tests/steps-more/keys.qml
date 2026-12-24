// SPDX-License-Identifier: LGPL-2.1-or-later
// A text field for type and key.
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: root

    property var keys: []

    width: 400
    height: 200
    visible: true

    TextField {
        id: field
        x: 10
        y: 10
        width: 380
        focus: true
        font.pixelSize: 18
        Keys.onPressed: event => root.keys.push(event.key)
    }
}
