import QtQuick
import QtQuick.Controls

ApplicationWindow {
    width: 320
    height: 200
    visible: true
    title: qsTr("Counter")

    CounterView {
        id: counterView
        anchors.fill: parent
        limit: 5
    }
}
