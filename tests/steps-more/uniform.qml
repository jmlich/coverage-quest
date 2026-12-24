// SPDX-License-Identifier: LGPL-2.1-or-later
// An empty black window: its screenshot must fail the check of shotcheck.
import QtQuick

Window {
    width: 64
    height: 64
    visible: true
    color: "black"
}
