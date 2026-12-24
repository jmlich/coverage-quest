import QtQuick

// Loaded as qrc:/Main.qml; ../other/Main.qml has the same name, so the report cannot tell which one ran.
Item {
    property int value: helper.compute(2)

    Helper {
        id: helper
    }
}
