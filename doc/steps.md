# UI test steps

A steps file is a UI test of the whole app: a plain text file of steps that click, type, check values and save
screenshots. The steps run inside the unchanged app, so the test sees the real app with its real QML and models. Under
`coverage-quest` the same run also gives the QML coverage, so you see which parts of the UI the test reached. Write
the file by hand, or [record it](#record-the-steps) while you use the app.

Unit tests (Qt Test, Qt Quick Test) load single components. The steps start the app as a user does, so they also
cover `main.cpp`, the main QML file and the way the parts work together. Use the steps for:

- a regression test of the user interface in `ctest` and in the CI,
- the coverage of the parts that no unit test loads,
- screenshots of every page, for example before and after a change in a pull request.

## Try the demo

The [counter example](../examples/counter) has a steps file,
[counter.steps](../examples/counter/tests/steps/counter.steps). Build the app and run it with the steps:

```bash
cmake -S examples/counter -B build-counter
cmake --build build-counter
coverage-quest --steps examples/counter/tests/steps/counter.steps --shots shots build-counter/counter
```

A window opens, the steps click through the app, and the app quits. It prints each step with its line number:

```
step 5: size 320 200
step 6: waitfor __window.width === 320
step 9: waitfor counterView.value === 0
step 10: shot 01-start
  saved shots/01-start.png
step 13: click incrementButton
step 14: click incrementButton
step 15: expect counterView.value === 2
...
test steps: PASS
```

When a step fails, the app prints the reason and quits with exit code 1:

```
step 3: expect counterView.value === 3
  FAILED: expected true: counterView.value === 3 is false
test steps: FAIL
```

The QML lines of the run are in `coverage-quest-hits/`, as for any other run under `coverage-quest`. The report of
the counter steps alone shows that they reach all of `CounterView.qml` except the handler of the **Remove** button,
which the steps don't click.

## Run the steps

`coverage-quest --steps FILE [--shots DIR] APP [ARGS...]` starts APP and runs the steps when the app shows its first
window. After the last step the app quits with exit code 0; at the first failed step, with exit code 1. The exit code
reaches the shell only when `main()` of the app returns the value of `exec()`: `return app.exec();`.

- `--shots DIR`: the folder for the screenshots; it is created when needed. Default: the current folder.
- `--junit FILE`: also write the result as JUnit XML, for a CI or a test management tool such as Xray. The steps file
  is one test case, named after the file. A failure names the step and its line number; the output of the steps is
  in `<system-out>`. The file is written also when the app quits before the last step.
- `QT_QPA_PLATFORM=offscreen`: no screen is needed, as in a CI. Leave it out to watch the steps in a window.
- `COVERAGE_QUEST_SHOT_COMMAND`: a program that saves the screenshot instead of the app, for example the screenshot
  tool of a compositor. `shot` runs it with the path of the PNG file as its only argument. It must exit with 0.

`--steps`, `--shots` and `--junit` set the variables `COVERAGE_QUEST_STEPS`, `COVERAGE_QUEST_SHOTS` and
`COVERAGE_QUEST_JUNIT`, which you can also set yourself.

## Run the steps in CTest

The counter example adds its steps as a test in [tests/CMakeLists.txt](../examples/counter/tests/CMakeLists.txt):

```cmake
find_package(coverage-quest)
if(coverage-quest_FOUND)
    add_test(NAME ui_counter
        COMMAND coverage-quest::coverage-quest --hits ${COVERAGE_QUEST_HITS_DIR}
            --steps ${CMAKE_CURRENT_SOURCE_DIR}/steps/counter.steps
            --shots ${CMAKE_CURRENT_BINARY_DIR}/screenshots
            --junit ${CMAKE_CURRENT_BINARY_DIR}/junit/ui_counter.xml $<TARGET_FILE:counter>)
    set_tests_properties(ui_counter PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        PASS_REGULAR_EXPRESSION "test steps: PASS")
endif()
```

`PASS_REGULAR_EXPRESSION` catches an app that ends before the last step with exit code 0, for example by
`Qt.exit(0)`. When the app quits early with `Qt.quit()`, it prints
`test steps: FAILED: the app quit before the last step` and exits with 1.

## Record the steps

To write a steps file by using the app, record it, then use the app and close it:

```bash
coverage-quest --record my.steps build-counter/counter
```

`--record` takes a steps file or a folder. A file that exists is continued. With a folder, the first steps file in it
is opened, or `scenario-1.steps` is made.

Each click and key becomes a step. In the counter demo, six clicks on **+** and one on **Reset** give:

```
# Recorded by coverage-quest --record. Add expect lines, then replay it with --steps (doc/steps.md).
size 320 200
click incrementButton
click incrementButton
click incrementButton
click incrementButton
click incrementButton
click incrementButton
click resetButton
```

| You do | The step |
|---|---|
| click an item with an id or objectName | `click NAME` |
| click anything else | `tap X Y` |
| press longer than the press-and-hold time (800 ms) | `hold X Y MS` |
| press, move, release | `drag X1 Y1 X2 Y2` |
| turn the mouse wheel, also with Ctrl | `wheel X Y DELTA [ctrl]` |
| move two fingers apart or together | `pinch X Y SCALE` |
| type text | `type TEXT` |
| press one of the keys of `key` | `key NAME` |
| wait more than one second | `wait 1000` |

Next to the app, the recorder opens its own window. Each change there is saved to the file at once:

- **Steps files:** the steps files of the folder, one test scenario each. Click one to open it; new steps go to the
  open file. **New** makes a file.
- **Steps:** edit a step in its field; **+** inserts an empty step below, **-** removes it, **Up** moves it up. The
  field at the bottom adds any step, for example `waitfor stack.depth === 2`.
- **Wait for** and **Expect:** click the button, then an item in the app, for example the page that has to load. The
  click doesn't reach the app. The window lists the conditions that hold for the named items there now, such as
  `waitfor __steps.item("loader").status === Loader.Ready`, `!stack.busy`, or a property and its value. Click one to
  add it.
- **Shot:** adds `shot 01`, `shot 02`, and so on.
- **Pause:** what you do in the app is not recorded until **Record**, for example to get the app ready.
- **Replay:** **Step** runs the next step, marked with an arrow; click a step number to make it the next one. **Run**
  in a row runs the steps up to that row, **Run all** to the end, **Stop** stops after the step that runs now. A dot
  shows the result: green passed, red failed. A failed step stays the next one, with its message under the list: fix
  it in its field and run it again. Nothing is recorded during a replay.

New steps, recorded or added, go in before the next step, so you can replay to a place and record from there. A new
file starts with all its steps done; a file that is there starts at its first step, with the app as it is now.

The window speaks the language of the user if `src/i18n` has it; English and Czech so far.

A recording checks only what you add with **Wait for** and **Expect**. Replay the file with `--steps`.

`click NAME` clicks the middle of the item, so the recorder writes it only when that hits the same place:

- The name is from the QML of the app. Ids inside Qt Quick Controls styles don't count.
- `click` finds the same item by the name: a second item with the same id, as in a delegate, gives `tap`.
- The press was in the middle half of the item. A press near the edge of a wide item, such as a slider, gives `tap`.

`tap`, `hold`, and `drag` use window coordinates, so they break when the layout changes. Give an id to the items you
click often.

Not recorded: the right and middle mouse buttons, touch with one or three fingers, and keys with Ctrl, Alt, or
Meta. Keys that `key` doesn't know become a comment, for example `# not recorded: the key Tab`. Spaces at the start or
end of the typed text are lost, because the steps file trims its lines.

`--record` sets the variable `COVERAGE_QUEST_RECORD`. With `--steps` too, the recorder writes what the steps do; the
tests of coverage-quest use that.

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
| `wheel X Y DELTA [ctrl]` | Turns the mouse wheel at window coordinates: 120 is one notch, a positive DELTA turns it away from you. `ctrl` holds Ctrl, as for zoom in many apps. |
| `pinch X Y SCALE` | Two fingers at X Y move apart (SCALE more than 1, zoom in) or together (less than 1). A `PinchHandler` or `PinchArea` gets about SCALE. |
| `type TEXT` | Sends the key presses of TEXT to the item with the active focus. |
| `key NAME` | Sends one key: `Return`, `Backspace`, `Escape`, `Left`, `Right`, `Up` or `Down`. |
| `shot NAME` | Saves the window to `NAME.png` in the screenshot folder. |
| `run COMMAND` | Runs COMMAND with `/bin/bash -c` in the folder of the steps file. Fails when it does not end with exit code 0 within 60 s. |

The counter steps use `size`, `waitfor`, `click`, `expect` and `shot`. More examples:

```
waitfor list.count === 4 2000
js root.title = "Test"
tap 250 30
hold 60 160 800
drag 170 160 250 160
click nameField
type Hello world
key Return
```

A number at the end of `waitfor` is the timeout, unless an operator stands before it: in `waitfor list.count === 4`
the 4 is part of the expression, and the timeout is 5000 ms.

The window gets its new size a moment after `size`. Wait for it before you use coordinates, as the counter steps do:
`waitfor __window.width === 320`.

`type` and `key` fail when no item has the active focus. Click a text field first to give it the focus.

`run` puts the system into a known state, for example with a script next to the steps file: `run ./prepare.sh`.
The command starts in the folder of the steps file, so such a path works wherever the test runs. It gets the
environment of the app. The app keeps running and drawing while the command runs. The lines that the command writes
to stdout and stderr are shown under the step. When the command fails, the message gives the exit code and the last
lines of its stderr. After 60 s the step fails and bash is killed; a program that bash started may go on.

## Expressions

`waitfor`, `expect` and `js` take a QML expression. It is evaluated in the context of the root object of the QML file
that the app loads: the window, when the file is a `Window` or `ApplicationWindow`, or the root item of a
`QQuickView`. So the expressions see:

- the ids of that QML file: `counterView` in the counter steps is the id of the `CounterView` in `main.qml`,
- the properties of its root object, and the context properties of the app,
- the imports of that file, so type names such as `ListView.Beginning` work,
- `__window`: the window, for example `waitfor __window.height === 200`,
- `__steps.item(NAME)`: the first visible item with this id or `objectName`, as `click` finds it, or `null`.

The ids of other QML files are not visible. Reach their items with `__steps.item()`, as the counter steps do for the
label in `CounterView.qml`:

```
expect __steps.item("valueLabel").text === "2 / 5"
expect __steps.item("no such item") === null
```

An expression can be any JavaScript expression, but a step is always one line.

## How items are found

`click NAME` and `__steps.item(NAME)` search the items of the window in tree order and take the first one that:

- has the id NAME in the QML file where it is created, or the `objectName` NAME,
- is visible, with all its parents, and has a width and a height above 0,
- has its center inside the window and inside each parent that clips, such as a `ListView` with `clip: true`.

The id works also inside other QML files and delegates. The root item of a QML file is found by the id given where it
is used: with `CounterView { id: counterView }` in `main.qml`, `click counterView` works, but an id inside
`CounterView.qml` on its root item does not. A `Popup`, `Dialog` or `Drawer` is found by its own id or `objectName`.

You don't need an `objectName` for most items: an id that the QML code has anyway is enough.

In a list, every row has the same id, so `click row` takes the first row in view. To reach another row:

- Use the view in an expression: `expect list.itemAtIndex(2).children[0].text === "Carol"`.
- Give the delegate an `objectName` made from the model data, and click it by that name: with
  `objectName: "row " + modelData` in the delegate, `click row Carol` clicks the row of Carol. `click` takes the
  rest of the line, so the name may contain spaces.
- Tap its window coordinates with `tap`.

`click` clicks the center of the item. It does not scroll the item into view and does not check that another item
covers it.

## Screenshots

`shot NAME` saves the window, not the screen. Start the names with a number, so that the files sort in the order of
the steps: `shot 01-start`, `shot 02-two`. Wait for animations before a shot, for example with
`waitfor stack.depth === 2 && !stack.busy` and then a short `wait`.

The window grab shows only what the app draws. A transparent window, whose background the compositor draws, needs
`COVERAGE_QUEST_SHOT_COMMAND` with the screenshot tool of the compositor.

## Tips

- Write in a comment at the top of the steps file what the steps cover and what they don't, as `counter.steps` does.
- Set the window size with `size` in the first steps. The coordinates of `tap` and the screenshots depend on it.
- Use `click` with an id rather than `tap` with coordinates: it still works when the layout changes.
- Wait for a condition with `waitfor` instead of a long `wait`: it goes on as soon as the condition is true and says
  what was wrong when it fails. Use `wait` only before a `shot`, for animations.
- `js` can open a page directly, which is shorter than clicking through the app:
  `js stack.push(Qt.resolvedUrl("pages/About.qml"))`.
- Run the app with its own home folder (`HOME` and the `XDG_*` folders), filled by a script before the test. Then the
  data of the developer stays untouched, and every run starts from the same state.
- An app that talks to services over D-Bus can run on a private bus: `dbus-run-session -- coverage-quest ...`.

## Limits

- Touch only in `pinch`. The other steps send mouse events, so a `TapHandler` that accepts only touch misses them.
- `drag` moves slowly, so a view scrolls by the distance of the drag but does not flick.
- `key` knows only the seven keys above. No modifiers such as Shift or Ctrl.
- The steps see one window, the first one the app shows. When it is hidden or deleted, as a splash screen, the steps
  go on in another visible window of the app. Other windows, and the system UI, are out of reach.
- No conditions or loops in the steps file. An expression can hold some logic.
- The app quits after the last step, so a steps file is one complete test.
- A `ListView` without `clip: true` can give a row that is outside the view but inside the window.
