// pragma ListPropertyAssignBehavior: Replace - the derived list replaces the base list.
pragma ListPropertyAssignBehavior: Replace
import QtQml

ListBase {
    property int count: items.length // hit
    items: [
        QtObject {
            property int v: 2 * 3 // hit
        }
    ]
}
