// SPDX-License-Identifier: LGPL-2.1-or-later
// A component in its own file: its ids are not visible to the expressions of the steps, but click finds them.
import QtQuick
import QtQuick.Controls

Rectangle {
    id: panelRoot

    property int innerClicks: 0

    color: "lightsteelblue"
    width: 160
    height: 50

    Button {
        id: innerButton
        x: 5
        y: 5
        width: 150
        height: 40
        text: "inner"
        onClicked: panelRoot.innerClicks++
    }
}
