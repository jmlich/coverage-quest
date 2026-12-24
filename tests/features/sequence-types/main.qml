// Sequence types list<int>, list<string>, list<QtObject> (QML Sequence Types, list QML Value Type)
import QtQml

QtObject {
    id: root

    property list<int> numbers: [1, 2, 3, 4] // hit
    property list<string> names: ["ann", "bob"] // hit
    property list<QtObject> children: [
        QtObject {
            property string tag: "first".toUpperCase() // hit
        },
        QtObject {
            property string tag: "second"
        }
    ]

    property int total: numbers.reduce((sum, n) => sum + n, 0) // hit
    property list<int> evens: numbers.filter(n => n % 2 === 0) // hit
    property string joined: names.join(", ") // hit

    function shout(list) {
        return list.map(s => s.toUpperCase()) // hit
    }

    function findTag(tag) {
        for (const child of children) { // hit
            if (child.tag === tag) // hit
                return child // hit
        }
        return null // miss
    }

    function clearAll() {
        numbers = [] // miss
        names.length = 0 // miss
    }

    Component.onCompleted: {
        numbers.push(5, 6) // hit
        names = ["carl", ...names] // hit
        console.log(total, evens, joined, shout(names)) // hit
        console.log(findTag("FIRST").tag, children.length, numbers.indexOf(6)) // hit
        numbers[0] = 10 // hit
        numbers.sort((a, b) => b - a) // hit
        console.log(numbers, names.includes("bob")) // hit
        Qt.quit() // hit
    }
}
