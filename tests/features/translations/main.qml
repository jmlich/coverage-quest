// qsTr, qsTrId, QT_TR_NOOP and qsTranslate in bindings and functions (Qt doc: "Writing Source Code for Translation").
import QtQuick

Item {
    id: root

    property int count: 3
    property bool german: false

    // A plain qsTr("literal") or qsTrId("id") becomes a translation binding without code: not a code line.
    property string title: qsTr("Title")
    property string titleId: qsTrId("app-title")
    property string items: qsTr("%n item(s)", "", count) // hit
    property string other: qsTranslate("Other", "Hello %1").arg(count) // hit
    property string lang: german ? qsTr("German") : qsTr("English") // hit

    // QT_TR_NOOP only marks the text for the translator; qsTr() translates it later.
    readonly property var names: [QT_TR_NOOP("red"), QT_TR_NOOP("green")] // hit

    function colorName(index) {
        return qsTr(names[index]) // hit
    }

    function byId(key) {
        return qsTrId(key) // hit
    }

    function neverTranslated() {
        return qsTranslate("Other", "Never") // miss
    }

    Component.onCompleted: {
        console.log(title, titleId, items, other, lang) // hit
        console.log(colorName(1), byId("app-title")) // hit
        Qt.quit() // hit
    }
}
