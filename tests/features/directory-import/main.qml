// Directory imports, plain and qualified (Qt doc: "Import Statements", directory imports).
import QtQuick
import "parts"
import "parts" as P

Item {
    Badge {
        id: badge
        label: "new".toUpperCase() // hit
    }

    P.Meter {
        id: meter
        value: badge.label.length * 10 // hit
    }

    P.Badge {
        id: qualified
        label: meter.full ? "full" : "partial" // hit
    }

    Component.onCompleted: {
        console.log(badge.shown, qualified.shown, meter.percent()) // hit
        Qt.quit() // hit
    }
}
