# More UI test steps: Qt Quick Controls, item lookup, windows, failures, screenshots and keys (doc/steps.md).
# A test named *-bug shows a bug: it states the right behaviour and is marked WILL_FAIL until the bug is fixed.

# The root item of a QQuickView, not a window.
qt_add_executable(viewapp viewapp.cpp)
target_link_libraries(viewapp PRIVATE Qt6::Gui Qt6::Quick)

# Fails on a black, white or empty screenshot.
qt_add_executable(shotcheck shotcheck.cpp)
target_link_libraries(shotcheck PRIVATE Qt6::Gui)

set(HITS ${CMAKE_CURRENT_BINARY_DIR}/hits)
set(SHOTS ${CMAKE_CURRENT_BINARY_DIR}/shots)
set(STEPS_QML ${CMAKE_CURRENT_SOURCE_DIR}/../steps/steps.qml)

# add_more_steps(NAME STEPS APP QML [ENV...]): runs APP QML under coverage-quest with the steps file.
function(add_more_steps NAME STEPS APP QML)
    add_test(NAME ${NAME}
        COMMAND ${COVERAGE_QUEST} --hits ${HITS} --steps ${CMAKE_CURRENT_SOURCE_DIR}/${STEPS} --shots ${SHOTS}
            ${APP} ${QML})
    set_tests_properties(${NAME} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LC_ALL=C.UTF-8;${ARGN}"
        TIMEOUT 30)
endfunction()

# add_steps_check(NAME EXIT REGEX STEPS_PATH APP QML): runs the steps and checks the exit code and the output; a hang
# of more than 15 s is a failure.
function(add_steps_check NAME EXIT REGEX STEPS_PATH APP QML)
    add_test(NAME ${NAME}
        COMMAND ${CMAKE_COMMAND} -DEXIT=${EXIT} -DOUTPUT=${REGEX} -DMAX_SECONDS=15
            -P ${CMAKE_CURRENT_SOURCE_DIR}/runcheck.cmake --
            ${COVERAGE_QUEST} --hits ${HITS} --steps ${STEPS_PATH} --shots ${SHOTS} ${APP} ${QML})
    set_tests_properties(${NAME} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LC_ALL=C.UTF-8"
        TIMEOUT 30)
endfunction()

set(PLAINAPP $<TARGET_FILE:plainapp>)
set(VIEWAPP $<TARGET_FILE:viewapp>)

# 1. Every step on Qt Quick Controls, in an ApplicationWindow
add_more_steps(more-controls controls.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/controls.qml)

# 2. Item lookup
add_more_steps(more-lookup lookup.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/lookup.qml)
add_steps_check(more-lookup-hidden-click 1 "timeout after 5000 ms: no visible item with the id or objectName hiddenItem"
    ${CMAKE_CURRENT_SOURCE_DIR}/lookup-hidden-click.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/lookup.qml)
add_more_steps(more-lookup-popup lookup-popup.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/lookup.qml)
add_more_steps(more-lookup-scrolled-row lookup-scrolled-row.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/lookup.qml)
add_more_steps(more-lookup-empty-name lookup-empty-name.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/lookup.qml)
add_more_steps(more-expression-type-names expression-type-names.steps ${PLAINAPP}
    ${CMAKE_CURRENT_SOURCE_DIR}/lookup.qml)

# Zoom: pinch with two touch points and the mouse wheel
add_more_steps(more-zoom zoom.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/zoom.qml)
add_steps_check(more-wheel-bad 1 "FAILED: wheel needs X Y DELTA \\[ctrl\\]"
    ${CMAKE_CURRENT_SOURCE_DIR}/wheel-bad.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/zoom.qml)
add_steps_check(more-pinch-bad 1 "FAILED: pinch needs X Y SCALE, SCALE more than 0"
    ${CMAKE_CURRENT_SOURCE_DIR}/pinch-bad.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/zoom.qml)

# 3. Windows
add_more_steps(more-quick-view view.steps ${VIEWAPP} ${CMAKE_CURRENT_SOURCE_DIR}/view.qml)
add_more_steps(more-created-later created-later.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/created-later.qml)
add_more_steps(more-two-windows two-windows.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/two-windows.qml)
# The steps go on in the main window after the splash window closes.
add_more_steps(more-splash-close splash.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/splash-close.qml)
# The steps runner lives on when the splash window is deleted.
add_steps_check(more-splash-destroy 0 "test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/splash.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/splash-destroy.qml)

# 4. Failures: exit codes and messages
add_steps_check(more-missing-file 1 "FAILED: cannot open .*/no-such.steps"
    ${CMAKE_CURRENT_SOURCE_DIR}/no-such.steps ${PLAINAPP} ${STEPS_QML})
# A file in a missing folder: the app must not run with no steps and never quit.
add_steps_check(more-missing-folder 1 "FAILED: cannot open"
    ${CMAKE_CURRENT_SOURCE_DIR}/no-such-folder/no-such.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-empty-file 0 "test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/empty.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-comments-only 0 "test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/comments-only.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-unknown-step 1 "step 2: frobnicate now\n  FAILED: unknown step: frobnicate\ntest steps: FAIL"
    ${CMAKE_CURRENT_SOURCE_DIR}/unknown-step.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-js-exception 1 "FAILED: [^\n]*Error: boom"
    ${CMAKE_CURRENT_SOURCE_DIR}/js-exception.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-expect-syntax-error 1 "FAILED: [^\n]*SyntaxError"
    ${CMAKE_CURRENT_SOURCE_DIR}/expect-syntax-error.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-expect-reference-error 1 "FAILED: [^\n]*ReferenceError: noSuchName is not defined"
    ${CMAKE_CURRENT_SOURCE_DIR}/expect-reference-error.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-waitfor-timeout 1 "FAILED: timeout after 700 ms: root.clicks === 99 is false"
    ${CMAKE_CURRENT_SOURCE_DIR}/waitfor-timeout.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-waitfor-zero 1 "step 3: [^\n]*\n  FAILED: timeout after 0 ms"
    ${CMAKE_CURRENT_SOURCE_DIR}/waitfor-zero.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-waitfor-parse 0 "test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/waitfor-parse.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-crlf 0 "test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/crlf.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-bom 0 "test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/bom.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-wait-not-a-number 1 "FAILED: wait needs MS"
    ${CMAKE_CURRENT_SOURCE_DIR}/wait-not-a-number.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-quit-early 1 "test steps: FAILED: the app quit before the last step"
    ${CMAKE_CURRENT_SOURCE_DIR}/quit-early.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-quit-exit-zero 0 "test steps: FAILED: the app quit before the last step"
    ${CMAKE_CURRENT_SOURCE_DIR}/quit-exit-zero.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-quit-last 0 "test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/quit-last.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-dialog-open 0 "test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/dialog-open.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/dialog-open.qml)

# JUnit XML: add_junit_check(NAME EXIT STEPS REGEX) runs the steps on steps.qml with --junit and checks the file.
find_program(XMLLINT xmllint)
function(add_junit_check NAME EXIT STEPS REGEX)
    set(JUNIT ${CMAKE_CURRENT_BINARY_DIR}/junit/${NAME}.xml)
    add_test(NAME ${NAME}
        COMMAND ${CMAKE_COMMAND} -DEXIT=${EXIT} -DMAX_SECONDS=15 -DJUNIT=${JUNIT} -DJUNIT_REGEX=${REGEX}
            -DXMLLINT=${XMLLINT} -P ${CMAKE_CURRENT_SOURCE_DIR}/runcheck.cmake --
            ${COVERAGE_QUEST} --hits ${HITS} --steps ${STEPS} --shots ${SHOTS} --junit ${JUNIT}
            ${PLAINAPP} ${STEPS_QML})
    set_tests_properties(${NAME} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LC_ALL=C.UTF-8"
        TIMEOUT 30)
endfunction()
string(CONCAT JUNIT_PASS
    "<testsuite name=\"coverage-quest steps\" tests=\"1\" failures=\"0\"[^>]*>[^<]*"
    "<testcase name=\"steps-pass\" classname=\"plainapp\" file=\"[^\"]*steps-pass.steps\" time=\"[0-9.]+\">[^<]*"
    "<system-out>[^<]*\n  saved [^<]*test steps: PASS\n</system-out>")
add_junit_check(more-junit-pass 0 ${CMAKE_CURRENT_SOURCE_DIR}/../steps/steps-pass.steps ${JUNIT_PASS})
# The failed step, with the special characters of XML escaped. A dot stands for the semicolon of an entity: a
# semicolon splits a CMake argument.
string(CONCAT JUNIT_ESCAPE
    "failures=\"1\".*<failure message=\"step 2: expect &quot.&lt.a &amp. 'b'&gt.&quot. === &quot.c&quot.: "
    "expected true: [^\"]* is false\"/>.*<system-out>[^<]*step 2: expect &quot.&lt.a &amp.")
add_junit_check(more-junit-escape 1 ${CMAKE_CURRENT_SOURCE_DIR}/junit-escape.steps ${JUNIT_ESCAPE})
add_junit_check(more-junit-quit-early 1 ${CMAKE_CURRENT_SOURCE_DIR}/quit-early.steps
    "<failure message=\"step [23]: [^\"]*: the app quit before the last step\"/>")
add_junit_check(more-junit-missing-file 1 ${CMAKE_CURRENT_SOURCE_DIR}/no-such.steps
    "<testcase name=\"no-such\"[^>]*>[^<]*<failure message=\"cannot open [^\"]*/no-such.steps\"/>")
add_junit_check(more-junit-control 0 ${CMAKE_CURRENT_SOURCE_DIR}/junit-control.steps
    "<system-out>[^<]*\n  \\[31mred\n")
# The summary of the GitHub CI reads these files; Python fails on a file that is not well-formed XML.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
    set(JUNIT_DIR ${CMAKE_CURRENT_BINARY_DIR}/junit)
    string(CONCAT JUNIT_SUMMARY
        "\\| more-junit-pass.xml \\| coverage-quest steps \\| 1 \\| 1 \\| 0 \\| 0 \\| [0-9.]+ \\|.*"
        "#### Failed tests.*\\| plainapp / junit-escape \\| step 2: expect \"&lt.a &amp. 'b'&gt.")
    add_test(NAME more-junit-summary
        COMMAND ${CMAKE_COMMAND} -DEXIT=0 -DOUTPUT=${JUNIT_SUMMARY} -P ${CMAKE_CURRENT_SOURCE_DIR}/runcheck.cmake --
            ${Python3_EXECUTABLE} -I ${PROJECT_SOURCE_DIR}/.github/scripts/junit-summary.py
            ${JUNIT_DIR}/more-junit-pass.xml ${JUNIT_DIR}/more-junit-escape.xml ${JUNIT_DIR}/more-junit-control.xml)
    set_tests_properties(more-junit-summary PROPERTIES
        DEPENDS "more-junit-pass;more-junit-escape;more-junit-control"
        ENVIRONMENT "GITHUB_STEP_SUMMARY=;GITHUB_ACTIONS=")
    # In GitHub Actions a failed test is also an error annotation, with the end of its output on escaped lines.
    add_test(NAME more-junit-annotation
        COMMAND ${CMAKE_COMMAND} -DEXIT=0
            "-DOUTPUT=::error title=plainapp / junit-escape::step 2: expect [^\n]*%0Atest steps: "
            -P ${CMAKE_CURRENT_SOURCE_DIR}/runcheck.cmake --
            ${Python3_EXECUTABLE} -I ${PROJECT_SOURCE_DIR}/.github/scripts/junit-summary.py
            ${JUNIT_DIR}/more-junit-escape.xml)
    set_tests_properties(more-junit-annotation PROPERTIES
        DEPENDS more-junit-escape
        ENVIRONMENT "GITHUB_STEP_SUMMARY=${CMAKE_CURRENT_BINARY_DIR}/junit/summary.md;GITHUB_ACTIONS=true")
endif()

# 5. Screenshots: not black, not empty, the size of the window
add_test(NAME more-shots-not-empty
    COMMAND shotcheck 400 500 ${SHOTS}/01-combo-open.png ${SHOTS}/02-dialog.png ${SHOTS}/03-second.png
        ${SHOTS}/04-scrolled.png)
add_test(NAME more-shots-not-empty-small
    COMMAND shotcheck 300 200 ${SHOTS}/created-later.png)
add_test(NAME more-shots-not-empty-view
    COMMAND shotcheck 400 300 ${SHOTS}/view.png)
set_tests_properties(more-shots-not-empty PROPERTIES DEPENDS more-controls)
set_tests_properties(more-shots-not-empty-small PROPERTIES DEPENDS more-created-later)
set_tests_properties(more-shots-not-empty-view PROPERTIES DEPENDS more-quick-view)
# shotcheck itself must fail on the shot of an empty black window
add_more_steps(more-shot-uniform shot-uniform.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/uniform.qml)
add_test(NAME more-shotcheck-uniform COMMAND shotcheck 64 64 ${SHOTS}/uniform.png)
set_tests_properties(more-shotcheck-uniform PROPERTIES DEPENDS more-shot-uniform WILL_FAIL TRUE)
# A relative --shots folder is taken from the folder where coverage-quest starts, not where the app runs.
add_test(NAME more-shots-relative
    COMMAND ${COVERAGE_QUEST} --hits ${HITS} --steps ${CMAKE_CURRENT_SOURCE_DIR}/shot-uniform.steps
        --shots shots-relative bash -c "cd / && exec \"$0\" \"$@\"" ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/uniform.qml)
set_tests_properties(more-shots-relative PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    TIMEOUT 30)
add_test(NAME more-shots-relative-saved
    COMMAND ${CMAKE_COMMAND} -E md5sum ${CMAKE_CURRENT_BINARY_DIR}/shots-relative/uniform.png)
set_tests_properties(more-shots-relative-saved PROPERTIES DEPENDS more-shots-relative)

# The same on X11 under Xvfb, with no window manager.
find_program(XVFB_RUN xvfb-run)
if(XVFB_RUN)
    set(XSHOTS ${CMAKE_CURRENT_BINARY_DIR}/shots-xcb)
    add_test(NAME more-controls-xcb
        COMMAND ${XVFB_RUN} -a -s "-screen 0 1024x768x24"
            ${COVERAGE_QUEST} --hits ${HITS} --steps ${CMAKE_CURRENT_SOURCE_DIR}/controls.steps --shots ${XSHOTS}
            ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/controls.qml)
    add_test(NAME more-keys-xcb
        COMMAND ${XVFB_RUN} -a -s "-screen 0 1024x768x24"
            ${COVERAGE_QUEST} --hits ${HITS} --steps ${CMAKE_CURRENT_SOURCE_DIR}/keys-non-ascii.steps
            --shots ${XSHOTS} ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/keys.qml)
    set_tests_properties(more-controls-xcb more-keys-xcb PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=xcb;LC_ALL=C.UTF-8"
        TIMEOUT 60
        RESOURCE_LOCK xvfb)
    add_test(NAME more-shots-not-empty-xcb
        COMMAND shotcheck 400 500 ${XSHOTS}/01-combo-open.png ${XSHOTS}/02-dialog.png ${XSHOTS}/03-second.png
            ${XSHOTS}/04-scrolled.png)
    add_test(NAME more-shots-not-empty-keys-xcb COMMAND shotcheck 400 200 ${XSHOTS}/keys-non-ascii.png)
    set_tests_properties(more-shots-not-empty-xcb PROPERTIES DEPENDS more-controls-xcb)
    set_tests_properties(more-shots-not-empty-keys-xcb PROPERTIES DEPENDS more-keys-xcb)
endif()

# 6. type and key
add_more_steps(more-keys-non-ascii keys-non-ascii.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/keys.qml)
add_more_steps(more-keys-emoji keys-emoji.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/keys.qml)
add_steps_check(more-keys-unknown 1 "FAILED: unknown key: Tab"
    ${CMAKE_CURRENT_SOURCE_DIR}/keys-unknown.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/keys.qml)
add_steps_check(more-keys-lowercase 1 "FAILED: unknown key: return"
    ${CMAKE_CURRENT_SOURCE_DIR}/keys-lowercase.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/keys.qml)
add_steps_check(more-no-focus 1 "FAILED: no item has active focus"
    ${CMAKE_CURRENT_SOURCE_DIR}/no-focus.steps ${VIEWAPP} ${CMAKE_CURRENT_SOURCE_DIR}/view.qml)

# 7. run: an external command
add_steps_check(more-run-pass 0
    "  out-line\n[^\n]*\n  err-line\n.*  PIPED\n.*  script in the steps folder\n.*test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/run-pass.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-run-exit-code 1
    "FAILED: the command ended with exit code 3; stderr ends with: first \\| some error\n"
    ${CMAKE_CURRENT_SOURCE_DIR}/run-exit-code.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-run-not-found 1 "FAILED: the command ended with exit code 127; stderr ends with: [^\n]*not found"
    ${CMAKE_CURRENT_SOURCE_DIR}/run-not-found.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-run-crash 1 "FAILED: the command crashed; no stderr"
    ${CMAKE_CURRENT_SOURCE_DIR}/run-crash.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-run-empty 1 "FAILED: run needs COMMAND"
    ${CMAKE_CURRENT_SOURCE_DIR}/run-empty.steps ${PLAINAPP} ${STEPS_QML})
add_steps_check(more-run-app-alive 0 "test steps: PASS"
    ${CMAKE_CURRENT_SOURCE_DIR}/run-app-alive.steps ${PLAINAPP} ${CMAKE_CURRENT_SOURCE_DIR}/run.qml)
