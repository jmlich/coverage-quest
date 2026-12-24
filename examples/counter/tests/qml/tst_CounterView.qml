import QtQuick
import QtTest
import "qrc:/"

TestCase {
    name: "CounterView"
    width: 300
    height: 300
    // TestCase is invisible by default, and mouse clicks do not reach invisible items.
    visible: true
    when: windowShown

    Component {
        id: viewComponent
        CounterView {
            width: 200
            height: 200
        }
    }

    // The view lays out its Column in a polish; clicks before it hit nothing.
    function createView(limit) {
        const view = createTemporaryObject(viewComponent, this, { limit: limit })
        verify(waitForPolish(view))
        return view
    }

    function test_label() {
        const view = createView(2)
        compare(view.label, "0 / 2")
    }

    function test_addUntilFull() {
        const view = createView(1)
        const add = findChild(view, "incrementButton")
        mouseClick(add)
        compare(view.label, "full")
        mouseClick(add)
        compare(view.value, 1)
    }

    function test_reset() {
        const view = createView(3)
        mouseClick(findChild(view, "incrementButton"))
        mouseClick(findChild(view, "resetButton"))
        compare(view.value, 0)
    }
}
