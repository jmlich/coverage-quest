.pragma library

// Not tested on purpose: the coverage report shows this function as missed.
function emptyMessage() {
    return "The counter is already at 0."
}

// "3 / 5", or "full" when the value reached the limit.
function progress(value, limit) {
    if (value >= limit) {
        return "full"
    }
    return value + " / " + limit
}
