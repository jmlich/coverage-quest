// SPDX-License-Identifier: LGPL-2.1-or-later
// Copyright (C) 2026 Jozef Mlich <jmlich83@gmail.com>
// A timer that counts while the steps run a command: the app must not block.
import QtQuick

Window {
    id: root

    property int ticks: 0
    property int before: 0

    width: 200
    height: 100
    visible: true

    Timer {
        interval: 50
        running: true
        repeat: true
        onTriggered: root.ticks++
    }
}
