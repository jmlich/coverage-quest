# UI test steps

coverage-quest can drive a QML app with a scripted UI test: a plain text file of steps that click, type, check values
and save screenshots. The steps run inside the unchanged app, so the test sees the real app with its real QML and
models, and the coverage shows which QML lines the steps reached. Use the steps for:

- a regression test of the user interface in `ctest` and in the CI,
- the coverage of a UI test,
- screenshots of every page, for example before and after a change in a pull request.

## Run the steps

Start the app with `--steps`:

```bash
QT_QPA_PLATFORM=offscreen coverage-quest --steps tests/example.steps --shots shots example-app
```

The preloaded library starts the steps when the app shows its first window. These variables set the run:

- `COVERAGE_QUEST_STEPS`: the steps file. `--steps FILE` sets it.
- `COVERAGE_QUEST_SHOTS`: the folder for the screenshots; it is created when needed. `--shots DIR` sets it. Default:
  the current folder.
- `COVERAGE_QUEST_SHOT_COMMAND`: a program that saves the screenshot instead of the app, for example the screenshot
  tool of a compositor. `shot` runs it with the path of the PNG file as its only argument. It must exit with 0.
- `QT_QPA_PLATFORM=offscreen`: no screen is needed. Leave it out to watch the steps run in a window.

The app prints each step. After the last step the app quits with exit code 0. At the first failed step it prints the
reason and quits with exit code 1:

```
test steps: tests/example.steps, screenshots in shots
step 1: waitfor rows.count === 4
step 2: click cancelButton
  FAILED: timeout after 5000 ms: no visible item with the id or objectName cancelButton
test steps: FAIL
```

The step number is the line number in the file. The exit code reaches the shell only when `main()` of the app returns
the value of `exec()`: `return app.exec();`.

When the app quits before the last step is done, for example with `Qt.quit()`, it prints
`test steps: FAILED: the app quit before the last step` and exits with 1. After `Qt.exit(0)` or
`QCoreApplication::exit(0)` the exit code stays 0. So in CTest, check the output too:

```cmake
set_tests_properties(ui-test PROPERTIES PASS_REGULAR_EXPRESSION "test steps: PASS")
```

## The steps file

One step per line. Empty lines and lines that start with `#` are ignored. The first word is the step, the rest of
the line is its argument.

| Step | What it does |
| --- | --- |
| `size WIDTH HEIGHT` | Resizes the window. |
| `wait MS` | Waits MS milliseconds. |
| `waitfor EXPR [TIMEOUT_MS]` | Waits until the expression is true. Fails after the timeout (default 5000 ms). |
| `expect EXPR` | Fails when the expression is false and prints its value. |
| `js EXPR` | Evaluates the expression, for example to call a function or to set a property. |
| `click NAME` | Waits up to 5000 ms until an item with this id or `objectName` is visible, then clicks its center. |
| `tap X Y` | Clicks at window coordinates. |
| `hold X Y [MS]` | Presses at window coordinates and releases after MS milliseconds (default 1500): press and hold. |
| `drag X1 Y1 X2 Y2` | Presses at X1 Y1, moves to X2 Y2 in ten steps, releases: a swipe or a slow scroll. |
| `type TEXT` | Sends the key presses of TEXT to the item with the active focus. |
| `key NAME` | Sends one key: `Return`, `Backspace`, `Escape`, `Left`, `Right`, `Up` or `Down`. |
| `shot NAME` | Saves the window to `COVERAGE_QUEST_SHOTS/NAME.png`. |

Examples:

```
size 720 1280
wait 500
waitfor rows.count === 4 2000
expect root.opened === "Carol"
js root.title = "Test"
click okButton
tap 250 30
hold 60 160
hold 60 160 800
drag 170 160 250 160
type Hello world
key Return
shot 01-main
```

A number at the end of `waitfor` is the timeout, unless an operator stands before it: in
`waitfor rows.count === 4` the 4 is part of the expression, and the timeout is 5000 ms.

The window gets its new size a moment after `size`. Wait for it before you use coordinates:
`waitfor __window.width === 720`.

`type` and `key` fail when no item has the active focus. Click a text field first to give it the focus.

## Expressions

`waitfor`, `expect` and `js` take a QML expression. It is evaluated in the context of the root object of the main QML
file: the window, when the QML file is a `Window` or `ApplicationWindow`, or the root item of a `QQuickView`. So the
ids of the main QML file and the properties of the root object are visible, for example `pageStack`, or a model that
the app sets as a context property. The imports of the main QML file are there too, so type names such as
`ListView.Beginning` work. Two more names are there:

- `__window`: the window, for example `waitfor __window.height === 1280`.
- `__steps.item(NAME)`: the first visible item with this id or `objectName`, as `click` finds it, or `null`. Use it
  for items of other QML files, whose ids the expressions cannot see:

  ```
  expect __steps.item("rowLabel").text === "Alice"
  expect __steps.item("no such item") === null
  ```

An expression can be any JavaScript expression, for example
`pageStack.currentItem.children[0].children.some(c => c.visible && c.headingText === "Open file")`.
A step is always one line.

## How items are found

`click NAME` and `__steps.item(NAME)` search the items of the window in tree order and take the first one that:

- has the id NAME in the QML file where it is created, or the `objectName` NAME,
- is visible, with all its parents, and has a width and a height above 0,
- has its center inside the window and inside each parent that clips, such as a `ListView` with `clip: true`.

The id works also inside other QML files and delegates, where the expressions cannot see it. The root item of a QML
file is found by the id given where it is used: with `Panel { id: myPanel }` in the main file, `click myPanel`
works, but the id inside `Panel.qml` does not. A `Popup`, `Dialog` or `Drawer` is found by its own id or
`objectName`.

You don't need an `objectName` for most items: an id that the QML code has anyway is enough.

In a list, every row has the same id, so `click row` takes the first row in view. To reach another row:

- Use the view in an expression: `expect rows.itemAtIndex(2).children[0].text === "Carol"`.
- Give the delegate an `objectName` made from the model data, when a step must click a given row:

  ```qml
  delegate: Rectangle {
      id: row
      objectName: "row " + modelData
      ...
  }
  ```

  ```
  click row Carol
  ```

  The name may contain spaces: `click` takes the rest of the line.
- Tap its window coordinates with `tap`.

`click` clicks the center of the item. It does not scroll the item into view and does not check that another item
covers it.

## Screenshots

`shot NAME` saves the window, not the screen, as `COVERAGE_QUEST_SHOTS/NAME.png`. Start the names with a number, so
that the files sort in the order of the steps: `shot 01-main`, `shot 02-settings`. Wait for animations before a shot,
for example `waitfor pageStack.depth === 2 && !pageStack.busy` and then a short `wait`.

The window grab shows only what the app draws. A transparent window, whose background the compositor draws, needs
`COVERAGE_QUEST_SHOT_COMMAND` with the screenshot tool of the compositor.

## Tips

- Run the app with its own home folder (`HOME` and the `XDG_*` folders), filled by a script before the test. Then the
  data of the developer stays untouched, and every run starts from the same state.
- Wait for a condition with `waitfor` instead of a long `wait`: it goes on as soon as the condition is true and says
  what was wrong when it fails. Use `wait` only before a `shot`, for animations.
- Set the window size with `size` in the first steps. Coordinates of `tap` depend on it. Test portrait and landscape.
- Use `click` with an id rather than `tap` with coordinates: it still works when the layout changes.
- `js` can open a page directly, which is shorter than clicking through the app:
  `js pageStack.push(Qt.resolvedUrl("pages/About.qml"))`.
- An app that talks to services over D-Bus can run on a private bus: `dbus-run-session -- coverage-quest ...`.
- Write in a comment at the top of the steps file what the steps cover and what they don't.

## Limits

- One mouse pointer only: no multi-touch, so no pinch. The steps send mouse events, not touch events.
- `drag` moves slowly, so a view scrolls by the distance of the drag but does not flick.
- `key` knows only the seven keys above. No modifiers such as Shift or Ctrl.
- The steps see one window, the first one the app shows. When it is hidden or deleted, as a splash screen, the
  steps go on in another visible window of the app. Other windows, and the system UI, are out of reach.
- No conditions or loops in the steps file. An expression can hold some logic.
- The app quits after the last step, so a steps file is one complete test.
