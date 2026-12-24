.pragma library

var cache = {}

function remember(key, value) {
    if (key in cache) { // hit
        return cache[key] // hit
    }
    cache[key] = value // hit
    return value // hit
}
