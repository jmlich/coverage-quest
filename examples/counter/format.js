.pragma library

// "3 / 5", or "full" when the value reached the limit.
function progress(value, limit) {
    if (value >= limit) {
        return "full"
    }
    return value + " / " + limit
}
