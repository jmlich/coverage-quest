# QML features to cover (Q8)

Source: [The QML Reference](https://doc.qt.io/qt-6/qmlreference.html), Qt 6.11, plus the Qt Quick types that run
code. Each feature gets a small project (fixture) with `// hit` and `// miss` markers in `tests/features/`.

Status: the folder in `tests/features/` that covers the feature (`module` is `tests/module/`, `cpptypes` is
`tests/cpptypes/`, `qrc_*` are tests of `tests/CMakeLists.txt`); **todo** = no fixture yet; **later** = after the first
release; **none** = no code runs, so no line is counted.

## The QML language

| Feature | Doc page | Status | Note |
|---|---|---|---|
| Static property values, `id`, `objectName` | Syntax basics | none | No code, no line (components). |
| Property bindings, multi-line bindings | Property binding | bindings | |
| `Qt.binding()`, assignment that breaks a binding | Property binding | bindings | |
| `readonly`, `required`, `alias`, `default`, `list<T>` properties | Object attributes | bindings, components, default-property | |
| Grouped properties (`font { pixelSize: ... }`, `anchors.*`) | Object attributes | grouped-properties | |
| Attached properties and attached signal handlers (`Keys.onPressed`, `ListView.onRemove`) | Object attributes, attached types | attached | `Component.onCompleted` is in the spike. |
| Signals with typed parameters, handlers, arrow handlers | Signal and handler event system | signals | |
| `onXChanged` handlers | Signal and handler event system | signals | |
| `Connections` with `function onX()` | Signal and handler event system | signals | |
| `signal.connect()` from JavaScript | Signal and handler event system | signals | |
| Methods, typed functions (`function f(a: int): int`) | Object attributes, type annotations | basic, module | |
| QML enumerations | Enumerations | components, enums | `enum` lines: none. |
| Inline components (`component X: Item {}`) | Defining object types | components | |
| Property shadowing, `final`, `virtual`, `override` | Override semantics | later | Qt 6.11; Qt 6.10 gives "Expected token `:`". |
| Pragmas: `ComponentBehavior`, `ListPropertyAssignBehavior`, `FunctionSignatureBehavior`, `NativeMethodBehavior`, `ValueTypeBehavior`, `Translator` | Structure of a QML document | pragmas | One fixture; `ComponentBehavior: Bound` is used in mvc-demo. |
| `pragma Singleton` (QML singleton) | Singletons in QML | singleton | Needs a `qmldir` or `QML_SINGLETON`. |
| Imports: module, qualified (`as Q`), directory, JavaScript | Import statements | imports, namespaces, directory-import | |
| Remote QML (http) | Resource loading and network transparency | later | |
| Scope and name resolution (`parent`, outer ids, component scope) | Scope and naming resolution | scope | |

## The QML type system

| Feature | Doc page | Status | Note |
|---|---|---|---|
| Value types (`point`, `rect`, `font`, `color`) and their methods | Value types | value-types | |
| Sequence types (`list<int>`, JS arrays to C++) | Sequence types | sequence-types | |
| Type assertions `as`, `instanceof` | Type annotations and assertions | type-assertions | |
| Namespaces | Namespaces | namespaces | |
| C++ types: `QML_ELEMENT`, `qmlRegisterType`, `Q_INVOKABLE`, `Q_ENUM` | Defining QML types from C++ | cpptypes | Calls into C++ count as C++ lines (gcov). |
| Context properties, `setInitialProperties()` | Embedding C++ objects with context properties | cpptypes | |
| QML modules (`qt_add_qml_module`, qmldir) vs `.qrc` | QML modules | module, qrc_basic, qrc_imports | Both must work. |

## JavaScript in QML

| Feature | Doc page | Status | Note |
|---|---|---|---|
| Statements, loops, `switch`, labels, `try`/`catch`/`finally`, generators | JavaScript expressions | javascript | |
| Modern syntax: destructuring, templates, spread, `?.`, `??`, arrows | JavaScript host environment | javascript | |
| `.js` resources: stateful, `.pragma library`, `.mjs` modules | Defining JavaScript resources | imports | |
| `Qt.include()` | Importing JavaScript resources | later | Deprecated. |
| Dynamic creation: `createObject`, `Qt.createComponent`, `Qt.createQmlObject` | Dynamic object creation | dynamic-creation | `Qt.createQmlObject` has no file: left out, see create-qml-object. |
| `Promise`, `Date`, `Number`, `XMLHttpRequest`, global objects | JavaScript host environment, QML global object | js-host | |
| `WorkerScript` | Qt Quick WorkerScript | worker-script | Its own engine in another thread (Q14); also in module. |

## Qt Quick types that run code

| Feature | Status | Note |
|---|---|---|
| `Loader` (active and inactive), `Repeater`, delegates with `required` | components | |
| `ListView`, `GridView`, `TableView` delegates, `ListModel` with `ListElement` | views, list-model | `ListElement`: none. |
| `Instantiator`, `DelegateChooser` | instantiator | |
| `Binding` element (`when`) | bindings | |
| `State`, `PropertyChanges`, `StateChangeScript`, `Transition`, `ScriptAction` | states | |
| `Behavior`, animations with scripted values | states, animations | |
| `Timer`, `Qt.callLater`, `Loader` with `source` and `asynchronous` | states, timers-and-loaders | |
| Input handlers (`TapHandler`, `DragHandler`), `MouseArea`, `Keys` | input | Needs events: Qt Quick Test or a scenario. |
| `qsTr()` and translations | translations | |
