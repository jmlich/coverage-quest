#!/usr/bin/env python3
# Writes a Markdown summary of JUnit XML files (from ctest --output-junit and coverage-quest --junit): one row per
# file, then the failed tests with their messages. It goes to $GITHUB_STEP_SUMMARY, or to stdout outside GitHub.
# In GitHub Actions each failed test is also an error annotation with the end of its output: annotations show in
# pull requests and can be read without the rights that the logs need.
# Usage: junit-summary.py [--title TITLE] FILE...
# A missing file is skipped, so the step can run after a failed build; the exit code is always 0.
import html
import os
import sys
import xml.etree.ElementTree as ElementTree


def table_cell(text):
    # One line, no column separator, no HTML tags
    return html.escape(" ".join(text.split()), quote=False).replace("|", "\\|")


def failure_message(testcase, failure):
    message = failure.get("message", "").strip()
    # ctest writes only "Failed"; the end of the output says why.
    if message in ("", "Failed"):
        output = testcase.findtext("system-out", default="").strip().splitlines()
        if output:
            message = (message + ": " if message else "") + output[-1]
    return message


def annotation(name, testcase, message):
    output = testcase.findtext("system-out", default="").strip().splitlines()
    text = "\n".join([message] + output[-10:])
    # The escapes of the workflow commands
    def escape(value):
        return value.replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")
    return "::error title=" + escape(name).replace(":", "%3A").replace(",", "%2C") + "::" + escape(text)


def main():
    arguments = sys.argv[1:]
    title = "Test results"
    if len(arguments) >= 2 and arguments[0] == "--title":
        title = arguments[1]
        arguments = arguments[2:]

    lines = ["### " + title, ""]
    rows = []
    failed = []
    for path in arguments:
        if not os.path.exists(path):
            continue
        root = ElementTree.parse(path).getroot()
        # A file has one testsuite, or testsuites around several
        suites = [root] if root.tag == "testsuite" else root.findall("testsuite")
        for suite in suites:
            tests = 0
            failures = 0
            skipped = 0
            # ctest writes no time of the suite
            time = 0.0
            for testcase in suite.iter("testcase"):
                tests += 1
                time += float(testcase.get("time", "0"))
                failure = testcase.find("failure")
                if failure is None:
                    failure = testcase.find("error")
                if failure is not None:
                    failures += 1
                    name = testcase.get("name", "")
                    if testcase.get("classname", name) != name:
                        name = testcase.get("classname") + " / " + name
                    failed.append((name, failure_message(testcase, failure)))
                    if os.environ.get("GITHUB_ACTIONS"):
                        print(annotation(name, testcase, failed[-1][1]))
                elif testcase.find("skipped") is not None or testcase.get("status") == "disabled":
                    skipped += 1
            passed = tests - failures - skipped
            rows.append([os.path.basename(path), suite.get("name", ""), str(tests), str(passed), str(failures),
                         str(skipped), "%.1f" % time])

    if not rows:
        lines.append("No JUnit files.")
    else:
        lines.append("| File | Suite | Tests | Passed | Failed | Skipped | Test time (s) |")
        lines.append("| --- | --- | --- | --- | --- | --- | --- |")
        for row in rows:
            lines.append("| " + " | ".join(table_cell(cell) for cell in row) + " |")
    if failed:
        lines += ["", "#### Failed tests", "", "| Test | Message |", "| --- | --- |"]
        for name, message in failed:
            lines.append("| " + table_cell(name) + " | " + table_cell(message) + " |")
    text = "\n".join(lines) + "\n\n"

    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as file:
            file.write(text)
    else:
        sys.stdout.write(text)


main()
