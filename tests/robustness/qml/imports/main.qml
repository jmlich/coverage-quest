import QtQuick
import RobustModule
import "importer.js" as Importer
import "entry.mjs" as Entry

Item {
    RobustWidget {
    }

    Component.onCompleted: {
        Importer.run(2) // hit
        Entry.start(3) // hit
        RobustHelpers.twice(4) // hit
        Qt.quit() // hit
    }
}
