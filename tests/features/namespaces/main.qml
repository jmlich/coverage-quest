// Qualified module imports with "as" (Import Statements: Importing into a Qualified Local Namespace)
import QtQuick as Q
import QtQml as QQ

Q.Item {
    id: root

    property int align: Q.Text.AlignRight // none: one enum value is not counted
    property int plainAlign: Q.Text.AlignLeft // none

    Q.Text {
        id: label
        text: "width " + root.width // hit
        horizontalAlignment: root.align === Q.Text.AlignRight ? Q.Text.AlignRight : Q.Text.AlignLeft // hit
    }

    QQ.Timer {
        id: timer
        interval: 1
        running: true
        onTriggered: root.finish() // hit
    }

    QQ.Connections {
        target: label // hit
        function onTextChanged() {
            console.log("text now", label.text) // hit
        }
    }

    function finish() {
        console.log(label.horizontalAlignment === Q.Text.AlignRight) // hit
        Qt.quit() // hit
    }

    function neverCalled() {
        return Q.Qt.rgba(0, 0, 0, 1) // miss
    }

    Q.Component.onCompleted: {
        root.width = 50 // hit
        if (label.font.pixelSize < 0) // hit
            console.log(QQ.Qt.platform.os) // miss
    }
}
