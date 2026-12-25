WorkerScript.onMessage = function (message) {
    let sum = 0 // hit
    for (let i = 0; i < message.n; i++) { // hit
        sum += i // hit
    }
    if (sum < 0) { // hit
        sum = 0 // miss
    }
    WorkerScript.sendMessage({ sum: sum }) // hit
}
