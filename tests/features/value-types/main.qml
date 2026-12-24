// Value types point, rect, size, color, font, vector2d, matrix4x4 (QML Value Types, Qt Quick Value Types)
import QtQuick

Item {
    id: root

    property point origin: Qt.point(1, 2) // hit
    property rect area: Qt.rect(0, 0, 40, 30) // hit
    property size box: Qt.size(area.width, area.height) // hit
    property color tint: Qt.rgba(1, 0, 0, 1) // hit
    property color plainColor: "blue"
    property font label: Qt.font({ family: "Sans", pointSize: 10 }) // hit
    property vector2d step: Qt.vector2d(3, 4) // hit
    property matrix4x4 scaleMatrix: Qt.matrix4x4(2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 2, 0, 0, 0, 0, 1) // hit

    property real stepLength: step.length() // hit
    property bool wide: area.width > area.height // hit
    property color darker: Qt.darker(tint, 2) // hit
    property bool bold: label.bold // hit

    function describe(p) {
        if (p.x > 100) // hit
            return "far" // miss
        return "near " + p.x // hit
    }

    function scaled(v) {
        return scaleMatrix.times(Qt.vector3d(v.x, v.y, 0)) // hit
    }

    function neverUsed() {
        return Qt.hsla(0.5, 0.5, 0.5, 1) // miss
    }

    Component.onCompleted: {
        console.log(describe(origin)) // hit
        console.log(scaled(step)) // hit
        console.log(step.plus(Qt.vector2d(1, 1)), step.dotProduct(step)) // hit
        console.log(tint.r, tint.hslHue, Qt.tint(tint, "#8000ff00")) // hit
        label.bold = true // hit
        area.width = 10 // hit
        console.log(wide, bold, box, stepLength, darker) // hit
        Qt.quit() // hit
    }
}
