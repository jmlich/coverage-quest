import QtQuick
import QtQml.WorkerScript

// Never quits: the worker and the main thread send messages to each other until the test stops the app.
Item {
    WorkerScript {
        source: "worker.js"
        onReadyChanged: sendMessage(0)
        onMessage: message => sendMessage(message)
    }
}
