WorkerScript.onMessage = function (n) {
    WorkerScript.sendMessage(n + 1)
}
