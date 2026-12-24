// Dynamic object creation and destroy() (Dynamic QML Object Creation from JavaScript)
import QtQuick

Item {
    id: root

    property int destroyedCount: 0

    function makePart() {
        const component = Qt.createComponent("Part.qml") // hit
        if (component.status !== Component.Ready) { // hit
            console.log("error", component.errorString()) // miss
            return null // miss
        }
        return component.createObject(root, { size: 3 }) // hit
    }

    function makeNever() {
        return Qt.createComponent("Never.qml").createObject(root) // miss
    }

    function makeInline() {
        return Qt.createQmlObject(`
            import QtQuick
            Item {
                property int base: 4
                property int twice: base * 2
            }`, root, "inline") // hit
    }

    Component.onCompleted: {
        const part = makePart() // hit
        part.grow() // hit
        console.log(part.doubled) // hit
        const inline = makeInline() // hit
        console.log(inline.twice) // hit
        part.Component.destruction.connect(() => destroyedCount++) // hit
        part.destroy() // hit
        inline.destroy() // hit
        Qt.callLater(() => { // hit
            console.log("destroyed", destroyedCount) // hit
            Qt.quit() // hit
        })
    }
}
