// A JavaScript resource without .pragma library: each importing QML file gets its own copy.
var calls = 0

function add(a, b) {
    calls++ // hit
    return a + b // hit
}

function unused() {
    return "unused" // miss
}
