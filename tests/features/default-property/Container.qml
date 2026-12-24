// A container whose children land in a default list property.
import QtQuick

QtObject {
    id: container

    default property list<QtObject> parts
    property int total: sumParts() // hit

    function sumParts() {
        let sum = 0 // hit
        for (let i = 0; i < parts.length; i++) // hit
            sum += parts[i].size // hit
        return sum // hit
    }

    function clear() {
        parts = [] // miss
    }
}
