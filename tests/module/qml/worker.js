WorkerScript.onMessage = function (n) {
    if (n > 100) {
        n = 100 // miss
    }
    WorkerScript.sendMessage(n * 2) // hit
}
