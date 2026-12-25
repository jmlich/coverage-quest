#!/bin/bash
# Edge cases of coverage-quest, coverage-quest-report and the preloaded collector that need more than one command.
# Usage: robust.sh CASE
# CMake sets: COVERAGE_QUEST, LIBRARY, REPORT_TOOL, MARKERCHECK, PLAINAPP, ROBUSTAPP, SOURCE (this folder), WORK (an
# empty folder for this case).
set -u

QML=$SOURCE/qml
export QT_QPA_PLATFORM=offscreen

function fail() {
    echo "FAIL $*"
    exit 1
}

# line_hits REPORT FILENAME LINE: the hits of a line in a Cobertura report, or "none" when the line is not in it.
function line_hits() {
    awk -v file="$2" -v line="$3" '
        /<class / { inFile = index($0, "filename=\"" file "\"") > 0 }
        inFile && /<line / && index($0, "number=\"" line "\"") > 0 {
            match($0, /hits="[0-9]+"/)
            print substr($0, RSTART + 6, RLENGTH - 7)
            found = 1
            exit
        }
        END { if (!found) print "none" }
    ' "$1"
}

# line_of FILE TEXT: the number of the first line of FILE that contains TEXT.
function line_of() {
    grep -n -F -m 1 "$2" "$1" | cut -d: -f1
}

# sum_hits REPORT: the hits of all lines added up.
function sum_hits() {
    grep -o 'hits="[0-9]*"' "$1" | tr -dc '0-9\n' | awk '{ sum += $1 } END { print sum + 0 }'
}

# attr REPORT NAME: an attribute of the <coverage> element.
function attr() {
    grep -m 1 '<coverage ' "$1" | grep -o "$2=\"[^\"]*\"" | cut -d'"' -f2
}

function report() {
    "$REPORT_TOOL" "$@"
}

function expect_hits() {
    local actual
    actual=$(line_hits "$1" "$2" "$3")
    [ "$actual" = "$4" ] || fail "$2:$3 has hits $actual, expected $4 ($5)"
}

# The process ends by a signal (SIGTERM, as from a test timeout): are its hits written?
function case_sigterm() {
    local status=0
    "$COVERAGE_QUEST" --hits "$WORK/hits" timeout -s TERM 3 "$PLAINAPP" "$QML/end/Robust.qml" || status=$?
    [ $status -eq 124 ] || fail "exit code $status, expected 124 from timeout"
    ls "$WORK"/hits/*.hits > /dev/null 2>&1 || fail "no .hits file after SIGTERM"
}

# SIGTERM while a WorkerScript runs in its thread: the hits of the worker engine are written too.
function case_worker_sigterm() {
    local status=0
    local line
    "$COVERAGE_QUEST" --hits "$WORK/hits" timeout -s TERM 2 "$PLAINAPP" "$QML/worker/Worker.qml" || status=$?
    [ $status -eq 124 ] || fail "exit code $status, expected 124 from timeout"
    report --root "$QML/worker" --hits "$WORK/hits" -o "$WORK/report.xml" || fail "report failed"
    line=$(line_of "$QML/worker/worker.js" "sendMessage(n + 1)")
    [ "$(line_hits "$WORK/report.xml" worker.js "$line")" -gt 0 ] 2> /dev/null || fail "no hits in worker.js"
}

# Qt.exit(3) from QML: the exit code goes through and the hits are written.
function case_qt_exit() {
    local status=0
    "$COVERAGE_QUEST" --hits "$WORK/hits" "$PLAINAPP" "$QML/qtexit/Exit.qml" || status=$?
    [ $status -eq 3 ] || fail "exit code $status, expected 3"
    report --root "$QML/qtexit" --hits "$WORK/hits" -o "$WORK/report.xml" || fail "report failed"
    "$MARKERCHECK" "$WORK/report.xml" "$QML/qtexit" || fail "markers"
}

# Two engines in one process, one after another and at the same time: two .hits files, both counted.
function case_two_engines() {
    local mode
    local count
    local line
    line=$(line_of "$QML/end/Robust.qml" "total += n")
    for mode in two-seq two-parallel; do
        "$COVERAGE_QUEST" --hits "$WORK/$mode" "$ROBUSTAPP" $mode "$QML/end/Robust.qml" || fail "$mode: app failed"
        count=$(ls "$WORK/$mode" | grep -c '\.hits$')
        [ "$count" -eq 2 ] || fail "$mode: $count .hits files, expected 2"
        report --root "$QML/end" --hits "$WORK/$mode" -o "$WORK/$mode.xml" || fail "$mode: report failed"
        # add() runs twice in each engine
        expect_hits "$WORK/$mode.xml" Robust.qml "$line" 4 "$mode"
    done
}

# Folder and file names with spaces and non-ASCII letters, also in the hits folder.
function case_unicode_paths() {
    local dir="$WORK/zdroj s mezerou/čeština ünïcode"
    mkdir -p "$dir"
    cp "$QML/end/Robust.qml" "$dir/Žluťoučký kůň.qml"
    "$COVERAGE_QUEST" --hits "$WORK/hits s mezerou" "$ROBUSTAPP" component "$dir/Žluťoučký kůň.qml" \
        || fail "app failed"
    report --root "$WORK/zdroj s mezerou" --hits "$WORK/hits s mezerou" -o "$WORK/report.xml" || fail "report failed"
    "$MARKERCHECK" "$WORK/report.xml" "$WORK/zdroj s mezerou" || fail "markers"
}

# The app loads the QML through a symlinked folder, the report gets the real folder.
function case_symlink_app() {
    mkdir -p "$WORK/real"
    cp "$QML/end/Robust.qml" "$WORK/real/"
    ln -s real "$WORK/link"
    "$COVERAGE_QUEST" --hits "$WORK/hits" "$ROBUSTAPP" component "$WORK/link/Robust.qml" || fail "app failed"
    report --root "$WORK/real" --hits "$WORK/hits" -o "$WORK/report.xml" || fail "report failed"
    "$MARKERCHECK" "$WORK/report.xml" "$WORK/real" || fail "markers"
}

# The app loads the real path, the report gets --root through a symlink.
function case_symlink_root() {
    mkdir -p "$WORK/real"
    cp "$QML/end/Robust.qml" "$WORK/real/"
    ln -s real "$WORK/link"
    "$COVERAGE_QUEST" --hits "$WORK/hits" "$ROBUSTAPP" component "$WORK/real/Robust.qml" || fail "app failed"
    report --root "$WORK/link" --hits "$WORK/hits" -o "$WORK/report.xml" || fail "report failed"
    "$MARKERCHECK" "$WORK/report.xml" "$WORK/link" || fail "markers"
}

# A symlink inside --root that points back up: every file must be in the report once.
function case_symlink_loop() {
    mkdir -p "$WORK/root/sub" "$WORK/hits"
    cp "$QML/end/Robust.qml" "$WORK/root/sub/"
    ln -s .. "$WORK/root/sub/up"
    timeout 60 "$REPORT_TOOL" --root "$WORK/root" --hits "$WORK/hits" -o "$WORK/report.xml" || fail "report failed"
    local count
    count=$(grep -c '<class ' "$WORK/report.xml")
    [ "$count" -eq 1 ] || fail "$count files in the report, expected 1"
}

# A QML file with a syntax error and a .js file in ES module syntax under --root: the report does not crash, writes
# the other files and names the broken ones. The exit code is 1 today.
function case_syntax_error() {
    mkdir -p "$WORK/root"
    cp "$QML/end/Robust.qml" "$WORK/root/"
    printf 'import QtQuick\nItem {\n    property int x: (\n' > "$WORK/root/Broken.qml"
    printf 'export function f() {\n    return 1\n}\n' > "$WORK/root/esm.js"
    "$COVERAGE_QUEST" --hits "$WORK/hits" "$ROBUSTAPP" component "$WORK/root/Robust.qml" || fail "app failed"
    local status=0
    report --root "$WORK/root" --hits "$WORK/hits" -o "$WORK/report.xml" > "$WORK/out.txt" 2>&1 || status=$?
    cat "$WORK/out.txt"
    [ $status -lt 128 ] || fail "report crashed, exit code $status"
    [ $status -eq 1 ] || fail "exit code $status, expected 1"
    grep -q 'cannot compile.*Broken.qml' "$WORK/out.txt" || fail "no warning for Broken.qml"
    grep -q 'cannot compile.*esm.js' "$WORK/out.txt" || fail "no warning for esm.js"
    grep -q 'esm.js.*leave it out with --exclude' "$WORK/out.txt" || fail "no --exclude hint"
    [ -f "$WORK/report.xml" ] || fail "no report written"
    expect_hits "$WORK/report.xml" Robust.qml "$(line_of "$QML/end/Robust.qml" "total += n")" 2 "good file"
}

# A QML file that does not load: the engine ran no QML and writes no .hits file.
function case_load_error() {
    local status=0
    mkdir -p "$WORK/root"
    printf 'import QtQuick\nItem {\n    property int x: (\n' > "$WORK/root/Broken.qml"
    "$COVERAGE_QUEST" --hits "$WORK/hits" "$PLAINAPP" "$WORK/root/Broken.qml" || status=$?
    [ $status -eq 2 ] || fail "exit code $status, expected 2"
    ! ls "$WORK"/hits/*.hits > /dev/null 2>&1 || fail "a .hits file of an engine that ran no QML"
}

# Two files with the same name: qrc:/Main.qml fits app/Main.qml and other/Main.qml. The report warns and skips that
# URL; Helper.qml from the same qrc folder is still right.
function case_qrc_ambiguous() {
    "$COVERAGE_QUEST" --hits "$WORK/hits" "$ROBUSTAPP" component qrc:/Main.qml || fail "app failed"
    report --root "$QML/dup" --hits "$WORK/hits" -o "$WORK/report.xml" 2> "$WORK/err.txt" || fail "report failed"
    cat "$WORK/err.txt"
    grep -q 'more source files fit qrc:/Main.qml - skipped' "$WORK/err.txt" || fail "no warning for qrc:/Main.qml"
    "$MARKERCHECK" "$WORK/report.xml" "$QML/dup" || fail "markers"
}

# --exclude, hidden folders and files, a build folder with CMakeCache.txt.
function case_exclude() {
    local root="$WORK/root"
    mkdir -p "$root/vendor" "$root/.hidden" "$root/build/sub" "$root/src"
    for file in src/A.qml vendor/V.qml .hidden/H.qml build/sub/B.qml .Dot.qml; do
        printf 'import QtQuick\nItem {\n    property int x: 1 + y\n    property int y: 2\n}\n' > "$root/$file"
    done
    printf 'function f() {\n    return 1\n}\n' > "$root/src/b.js"
    touch "$root/build/CMakeCache.txt"
    mkdir -p "$WORK/hits"
    report --root "$root" --hits "$WORK/hits" -o "$WORK/report.xml" --exclude '^vendor/' || fail "report failed"
    local names
    names=$(grep -o 'filename="[^"]*"' "$WORK/report.xml" | cut -d'"' -f2 | tr '\n' ' ')
    [ "$names" = "src/A.qml src/b.js " ] || fail "files in the report: $names; expected src/A.qml src/b.js"
}

# An --exclude that is no regular expression must be an error, not leave out nothing.
function case_exclude_invalid() {
    mkdir -p "$WORK/root" "$WORK/hits"
    cp "$QML/end/Robust.qml" "$WORK/root/"
    local status=0
    report --root "$WORK/root" --hits "$WORK/hits" -o "$WORK/report.xml" --exclude 'Robust(' || status=$?
    [ $status -ne 0 ] || fail "invalid --exclude accepted, exit code 0"
}

# An in-source build: the CMakeCache.txt is in --root itself. The sources must still be found.
function case_root_is_build() {
    mkdir -p "$WORK/root" "$WORK/hits"
    cp "$QML/end/Robust.qml" "$WORK/root/"
    touch "$WORK/root/CMakeCache.txt"
    report --root "$WORK/root" --hits "$WORK/hits" -o "$WORK/report.xml" || fail "report failed"
    grep -q 'filename="Robust.qml"' "$WORK/report.xml" || fail "Robust.qml is not in the report"
}

# Many processes write into one hits folder at the same time, as under ctest -j8: nothing is lost.
function case_parallel() {
    local i
    for i in 1 2; do
        "$COVERAGE_QUEST" --hits "$WORK/serial" "$ROBUSTAPP" component "$QML/end/Robust.qml" || fail "serial run"
    done
    "$COVERAGE_QUEST" --hits "$WORK/parallel" bash -c '
        for i in $(seq 32); do
            "$0" component "$1" &
        done
        wait' "$ROBUSTAPP" "$QML/end/Robust.qml" || fail "parallel runs"
    local files
    files=$(ls "$WORK/parallel" | grep -c '\.hits$')
    [ "$files" -eq 32 ] || fail "$files .hits files, expected 32"
    report --root "$QML/end" --hits "$WORK/serial" -o "$WORK/serial.xml" || fail "report serial"
    report --root "$QML/end" --hits "$WORK/parallel" -o "$WORK/parallel.xml" || fail "report parallel"
    local serial
    local parallel
    serial=$(sum_hits "$WORK/serial.xml")
    parallel=$(sum_hits "$WORK/parallel.xml")
    [ "$serial" -gt 0 ] || fail "no hits in the serial run"
    [ $((serial * 16)) -eq "$parallel" ] || fail "parallel hits $parallel, expected 16 x $serial"
    if grep -v -h -E $'^[^\t]+\t[0-9]+\t[0-9]+$' "$WORK"/parallel/*.hits; then
        fail "broken lines in the .hits files"
    fi
}

# Two runs whose processes get the same PID (fresh PID namespaces, as in containers): the hits add up.
function case_same_pid() {
    unshare -r -p -f true 2> /dev/null || exit 77
    local i
    # In the ASan build: LeakSanitizer in unshare cannot fork after the namespace ended.
    for i in 1 2; do
        ASAN_OPTIONS=detect_leaks=0 "$COVERAGE_QUEST" --hits "$WORK/hits" \
            unshare -r -p -f "$ROBUSTAPP" component "$QML/end/Robust.qml" \
            || fail "run $i"
    done
    report --root "$QML/end" --hits "$WORK/hits" -o "$WORK/report.xml" || fail "report failed"
    expect_hits "$WORK/report.xml" Robust.qml "$(line_of "$QML/end/Robust.qml" "total += n")" 4 "two runs"
}

# An LD_PRELOAD from the caller stays, after the library.
function case_wrapper_preload() {
    local out
    # In the ASan build, the library preloaded into the bash of the wrapper needs the option, as the wrapper sets it
    out=$(ASAN_OPTIONS=verify_asan_link_order=0 LD_PRELOAD="$LIBRARY" "$COVERAGE_QUEST" --hits "$WORK/hits" \
        bash -c 'echo "$LD_PRELOAD"') \
        || fail "wrapper failed"
    [ "$out" = "$(readlink -f "$LIBRARY"):$LIBRARY" ] || fail "LD_PRELOAD is $out"
}

# --hits as the last argument: a usage message and exit code 2.
function case_wrapper_hits_no_value() {
    local status=0
    "$COVERAGE_QUEST" --hits > "$WORK/out.txt" 2>&1 || status=$?
    cat "$WORK/out.txt"
    [ $status -eq 2 ] || fail "exit code $status, expected 2"
    grep -q '^Usage: coverage-quest' "$WORK/out.txt" || fail "no usage message"
}

# An app that does not exist: exit code 127, as from a shell.
function case_wrapper_no_app() {
    local status=0
    (cd "$WORK" && "$COVERAGE_QUEST" --hits hits ./no-such-app) || status=$?
    [ $status -eq 127 ] || fail "exit code $status, expected 127"
}

# Arguments with spaces, empty arguments and option-like arguments reach the app unchanged.
function case_wrapper_args() {
    local out
    out=$("$COVERAGE_QUEST" --hits "$WORK/hits" bash -c 'printf "[%s]" "$@"' x "a b" "" "--hits" "*" ' c ') \
        || fail "wrapper failed"
    [ "$out" = "[a b][][--hits][*][ c ]" ] || fail "arguments: $out"
}

# COVERAGE_QUEST_DIR from an outer call (coverage-quest around ctest): an inner call without --hits uses it.
function case_wrapper_outer_dir() {
    mkdir -p "$WORK/elsewhere"
    (cd "$WORK/elsewhere" && "$COVERAGE_QUEST" --hits "$WORK/outer" \
        "$COVERAGE_QUEST" "$ROBUSTAPP" component "$QML/end/Robust.qml") || fail "nested run"
    local count
    count=$(ls "$WORK/outer" | grep -c '\.hits$')
    [ "$count" -eq 1 ] || fail "$count .hits files in the outer folder, expected 1"
    [ ! -e "$WORK/elsewhere/coverage-quest-hits" ] || fail "inner call wrote to ./coverage-quest-hits"
    report --root "$QML/end" --hits "$WORK/outer" -o "$WORK/report.xml" || fail "report failed"
    expect_hits "$WORK/report.xml" Robust.qml "$(line_of "$QML/end/Robust.qml" "total += n")" 2 "nested"
}

# An empty hits folder: every file is in the report with 0 hits.
function case_hits_empty() {
    mkdir -p "$WORK/hits"
    report --root "$QML/end" --hits "$WORK/hits" -o "$WORK/report.xml" || fail "report failed"
    [ "$(attr "$WORK/report.xml" lines-covered)" = 0 ] || fail "lines covered"
    [ "$(attr "$WORK/report.xml" lines-valid)" -gt 0 ] || fail "no lines valid"
}

# A hits folder that does not exist (a typing error in --hits) must be an error, not a report with 0 %.
function case_hits_missing() {
    local status=0
    report --root "$QML/end" --hits "$WORK/no-such-folder" -o "$WORK/report.xml" || status=$?
    [ $status -ne 0 ] || fail "missing hits folder accepted, exit code 0"
}

# A generated QML file of more than 5000 lines: right counts and a report in a few seconds.
function case_large() {
    local root="$WORK/root"
    local file="$root/Large.qml"
    local count=1000
    local i
    mkdir -p "$root"
    {
        echo "import QtQuick"
        echo ""
        echo "Item {"
        for ((i = 0; i < count; i++)); do
            echo "    function f$i(x) {"
            if ((i % 2 == 0)); then
                echo "        var y = x + $i // hit"
                echo "        return y * 2 // hit"
            else
                echo "        var y = x + $i // miss"
                echo "        return y * 2 // miss"
            fi
            echo "    }"
            echo ""
        done
        echo "    Component.onCompleted: {"
        for ((i = 0; i < count; i += 2)); do
            echo "        f$i($i) // hit"
        done
        echo "    }"
        echo "}"
    } > "$file"
    echo "Large.qml: $(wc -l < "$file") lines"
    local start=$SECONDS
    "$COVERAGE_QUEST" --hits "$WORK/hits" "$ROBUSTAPP" component "$file" || fail "app failed"
    echo "app: $((SECONDS - start)) s"
    start=$SECONDS
    report --root "$root" --hits "$WORK/hits" -o "$WORK/report.xml" || fail "report failed"
    echo "report: $((SECONDS - start)) s"
    [ $((SECONDS - start)) -lt 30 ] || fail "report took more than 30 s"
    "$MARKERCHECK" "$WORK/report.xml" "$root" || fail "markers"
    # each function: its first line and two body lines; the handler: its first line and one call per even function
    [ "$(attr "$WORK/report.xml" lines-valid)" -eq $((count * 3 + 1 + count / 2)) ] \
        || fail "lines valid $(attr "$WORK/report.xml" lines-valid)"
    [ "$(attr "$WORK/report.xml" lines-covered)" -eq $((count / 2 * 3 + 1 + count / 2)) ] \
        || fail "lines covered $(attr "$WORK/report.xml" lines-covered)"
}

rm -rf "$WORK"
mkdir -p "$WORK"
"case_$1"
echo "PASS $1"
