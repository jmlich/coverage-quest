import QtQuick

Item {
    Component.onCompleted: {
        console.log("Exit.qml: Qt.exit(3)") // hit
        Qt.exit(3) // hit
    }
}
