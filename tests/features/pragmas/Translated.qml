// pragma Translator sets the translation context of qsTr in this file.
pragma Translator: "PragmaContext"
import QtQml

QtObject {
    // A plain qsTr("literal") binding becomes a translation binding without code, so it is not a code line.
    property string label: qsTr("Hello")
    property string greeting: qsTr("Hello %1").arg("you") // hit

    function farewell() {
        return qsTr("Bye") // miss
    }
}
