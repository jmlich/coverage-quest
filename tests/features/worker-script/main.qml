import QtQuick
import QtQml.WorkerScript

// The worker JS runs in its own engine in another thread.
Item {
    WorkerScript {
        source: "worker.js"
        onReadyChanged: {
            if (ready) // hit
                sendMessage({ n: 3 }) // hit
        }
        onMessage: message => {
            console.log("worker replied", message.sum) // hit
            Qt.quit() // hit
        }
    }
}
