// JavaScript host environment: Promise, Date, Number, Math, JSON, String, console (JavaScript Host Environment)
import QtQml

QtObject {
    id: root

    function checkAsync(value) {
        return new Promise((resolve, reject) => { // hit
            if (value > 0) // hit
                resolve(value * 2) // hit
            else
                reject(new Error("negative")) // hit
        })
    }

    function dates() {
        const day = new Date(2024, 0, 31, 12, 30) // hit
        console.log(day.toLocaleString(Qt.locale("C"), "yyyy-MM-dd")) // hit
        console.log(Qt.formatDateTime(day, "hh:mm"), Date.fromLocaleString(Qt.locale("C"), "2024", "yyyy")) // hit
        if (day.getDay() === 6) // hit
            console.log("Saturday") // miss
    }

    function numbers() {
        const n = Math.max(3.14159, Math.PI) // hit
        console.log(n.toFixed(2), (1234.5).toLocaleString(Qt.locale("C"), "f", 1), Math.round(n)) // hit
        const data = JSON.parse('{"a": [1, 2]}') // hit
        console.log(JSON.stringify(data), "a-b-c".split("-").length, " x ".trim().padStart(3, ".")) // hit
        if (Number.isNaN(n)) // hit
            console.warn("not a number") // miss
    }

    function makeRequest() {
        // XMLHttpRequest of a local file needs QML_XHR_ALLOW_FILE_READ=1, so it is not called here
        const xhr = new XMLHttpRequest() // miss
        xhr.open("GET", Qt.resolvedUrl("main.qml")) // miss
        xhr.send() // miss
    }

    Component.onCompleted: {
        dates() // hit
        numbers() // hit
        console.info("info", "%1 done".arg("numbers")) // hit
        console.assert(true, "never shown") // hit
        checkAsync(2).then(v => { // hit
            console.log("then", v) // hit
        })
        checkAsync(-1) // hit
            .then(v => { // hit
                console.log("unexpected", v) // miss
            })
            .catch(e => { // hit
                console.log("catch", e.message) // hit
            })
        Qt.callLater(Qt.quit) // hit
    }
}
