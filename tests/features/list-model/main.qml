// ListModel changed from JavaScript: append, set, setProperty, move, remove, count changes and dynamicRoles.
import QtQuick

Item {
    id: root

    property int changes: 0
    property string firstName: people.count > 0 ? people.get(0).name : "" // hit

    ListModel {
        id: people
        ListElement { name: "Ann"; age: 30 }

        onCountChanged: {
            root.changes++ // hit
            if (count > 100) {
                console.log("too many") // miss
            }
        }
    }

    ListModel {
        id: loose
        dynamicRoles: true // roles may change type at run time
    }

    Component.onCompleted: {
        people.append({ name: "Bob", age: 25 }) // hit
        people.set(0, { name: "Cid", age: 40 }) // hit
        people.setProperty(1, "age", 26) // hit
        people.move(0, 1, 1) // hit
        people.remove(0) // hit
        console.log(people.count, root.changes, root.firstName) // hit

        loose.append({ value: 1 }) // hit
        loose.set(0, { value: "text" }) // hit: allowed only with dynamicRoles
        console.log(loose.get(0).value) // hit
        if (loose.count === 0) {
            console.log("empty") // miss
        }
        Qt.quit() // hit
    }
}
