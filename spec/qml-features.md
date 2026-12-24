# QML features to cover (Q8)

Source: [The QML Reference](https://doc.qt.io/qt-6/qmlreference.html), Qt 6.11, plus the Qt Quick types that run
code. Each feature gets a small project (fixture) with `// hit` and `// miss` markers, like `spike/fixtures/`.

Status: **spike** = a spike fixture has it and the line counts match; **todo** = no fixture yet; **later** = after
the first release; **none** = no code runs, so no line is counted.

## The QML language

| Feature | Doc page | Status | Note |
|---|---|---|---|
| Static property values, `id`, `objectName` | Syntax basics | none | No code, no line (spike: components). |
| Property bindings, multi-line bindings | Property binding | spike: bindings | |
| `Qt.binding()`, assignment that breaks a binding | Property binding | spike: bindings | |
| `readonly`, `required`, `alias`, `default`, `list<T>` properties | Object attributes | spike: bindings, components | `default` not yet. |
| Grouped properties (`font { pixelSize: ... }`, `anchors.*`) | Object attributes | todo | |
| Attached properties and attached signal handlers (`Keys.onPressed`, `ListView.onRemove`) | Object attributes, attached types | todo | `Component.onCompleted` is in the spike. |
| Signals with typed parameters, handlers, arrow handlers | Signal and handler event system | spike: signals | |
| `onXChanged` handlers | Signal and handler event system | spike: signals | |
| `Connections` with `function onX()` | Signal and handler event system | spike: signals | |
| `signal.connect()` from JavaScript | Signal and handler event system | spike: signals | |
| Methods, typed functions (`function f(a: int): int`) | Object attributes, type annotations | spike: basic, aot | |
| QML enumerations | Enumerations | spike: components | `enum` lines: none. |
| Inline components (`component X: Item {}`) | Defining object types | spike: components | |
| Property shadowing, `final`, `virtual`, `override` | Override semantics | later | Qt 6.11; Qt 6.10 gives "Expected token `:`". |
| Pragmas: `ComponentBehavior`, `ListPropertyAssignBehavior`, `FunctionSignatureBehavior`, `NativeMethodBehavior`, `ValueTypeBehavior`, `Translator` | Structure of a QML document | todo | One fixture; `ComponentBehavior: Bound` is used in mvc-demo. |
| `pragma Singleton` (QML singleton) | Singletons in QML | todo | Needs a `qmldir` or `QML_SINGLETON`. |
| Imports: module, qualified (`as Q`), directory, JavaScript | Import statements | spike: imports | Directory import: todo. |
| Remote QML (http) | Resource loading and network transparency | later | |
| Scope and name resolution (`parent`, outer ids, component scope) | Scope and naming resolution | todo | |

## The QML type system

| Feature | Doc page | Status | Note |
|---|---|---|---|
| Value types (`point`, `rect`, `font`, `color`) and their methods | Value types | todo | |
| Sequence types (`list<int>`, JS arrays to C++) | Sequence types | todo | |
| Type assertions `as`, `instanceof` | Type annotations and assertions | todo | |
| Namespaces | Namespaces | todo | |
| C++ types: `QML_ELEMENT`, `qmlRegisterType`, `Q_INVOKABLE`, `Q_ENUM` | Defining QML types from C++ | todo | Calls into C++ count as C++ lines (gcov). |
| Context properties | Embedding C++ objects with context properties | todo | |
| QML modules (`qt_add_qml_module`, qmldir) vs `.qrc` | QML modules | spike: aot, qrc_basic | Both must work. |

## JavaScript in QML

| Feature | Doc page | Status | Note |
|---|---|---|---|
| Statements, loops, `switch`, labels, `try`/`catch`/`finally`, generators | JavaScript expressions | spike: javascript | |
| Modern syntax: destructuring, templates, spread, `?.`, `??`, arrows | JavaScript host environment | spike: javascript | |
| `.js` resources: stateful, `.pragma library`, `.mjs` modules | Defining JavaScript resources | spike: imports | |
| `Qt.include()` | Importing JavaScript resources | later | Deprecated. |
| Dynamic creation: `createObject`, `Qt.createComponent`, `Qt.createQmlObject` | Dynamic object creation | spike: components | `createObject` only. `Qt.createQmlObject` has no file: decide what to report. |
| `Promise`, `Date`, `Number`, `XMLHttpRequest`, global objects | JavaScript host environment, QML global object | todo | |
| `WorkerScript` | Qt Quick WorkerScript | later | Its own engine (Q7). |

## Qt Quick types that run code

| Feature | Status | Note |
|---|---|---|
| `Loader` (active and inactive), `Repeater`, delegates with `required` | spike: components | |
| `ListView`, `GridView`, `TableView` delegates, `ListModel` with `ListElement` | todo | `ListElement`: none. |
| `Instantiator`, `DelegateChooser` | todo | |
| `Binding` element (`when`) | spike: bindings | |
| `State`, `PropertyChanges`, `StateChangeScript`, `Transition`, `ScriptAction` | spike: states | |
| `Behavior`, animations with scripted values | spike: states | |
| `Timer`, `Qt.callLater` | spike: states | |
| Input handlers (`TapHandler`, `DragHandler`), `MouseArea`, `Keys` | todo | Needs events: Qt Quick Test or a scenario. |
| `qsTr()` and translations | todo | |
