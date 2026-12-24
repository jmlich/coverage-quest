import QtQuick

QtObject {
    id: root

    function statements(n) {
        const list = [1, 2, 3] // hit
        let total = 0 // hit
        for (const x of list) { // hit
            total += x // hit
        }
        for (let i = 0; i < n; i++) { // hit
            total += i // hit
        }
        while (total > 100) { // hit
            total -= 100 // miss
        }
        switch (n) { // hit
        case 1:
            total += 1 // miss
            break // miss
        case 3:
            total += 3 // hit
            break // hit
        default:
            total = 0 // miss
        }
        outer: for (let a = 0; a < 3; a++) { // hit
            for (let b = 0; b < 3; b++) { // hit
                if (b === 1) // hit
                    continue outer // hit
            }
        }
        return total // hit
    }

    function modern() {
        const obj = { a: 1, nested: { b: 2 } } // hit
        const { a, nested: { b } } = obj // hit
        const text = `${a} and ${b}` // hit
        const spread = [...[a, b], 3] // hit
        const missing = obj.missing?.deep ?? "default" // hit
        const square = x => x * x // hit
        return text + spread.length + missing + square(3) // hit
    }

    function errors() {
        try {
            throw new Error("expected") // hit
        } catch (e) {
            console.log("caught", e.message) // hit
        } finally {
            console.log("finally") // hit
        }
        try {
            return 1 // hit
        } catch (e) {
            return 2 // miss
        }
    }

    function* generator() {
        yield 1 // hit
        yield 2 // hit
        yield 3 // miss
    }

    function classes() {
        class Animal {
            constructor(name) {
                this.name = name // hit
            }
            speak() {
                return this.name + " speaks" // hit
            }
        }
        class Dog extends Animal {
            speak() {
                return super.speak() + " loudly" // hit
            }
        }
        return new Dog("Rex").speak() // hit
    }

    function promises() {
        new Promise(resolve => resolve(5)) // hit
            .then(v => { // hit
                console.log("then", v) // hit
                Qt.quit() // hit
            })
    }

    Component.onCompleted: {
        statements(3) // hit
        modern() // hit
        errors() // hit
        const it = generator() // hit
        it.next() // hit
        it.next() // hit
        classes() // hit
        promises() // hit
    }
}
