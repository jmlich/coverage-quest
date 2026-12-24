# A user project of the installed coverage-quest: tests/package.cmake configures it with find_package.
cmake_minimum_required(VERSION 3.22)

project(consumer LANGUAGES NONE)

find_package(coverage-quest 0.1 REQUIRED)
enable_testing()

# A test as the project has it; coverage_quest_wrap_tests gives it the QML coverage.
add_test(NAME basic COMMAND ${PLAINAPP} ${QML_DIR}/main.qml)
set_tests_properties(basic PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
coverage_quest_wrap_tests(basic)

# The imported command works in add_test.
add_test(NAME wrapper COMMAND coverage-quest::coverage-quest --hits ${CMAKE_BINARY_DIR}/wrapper-hits
    ${CMAKE_COMMAND} -E true)

coverage_quest_add_report(qml-report ${QML_DIR} ${CMAKE_BINARY_DIR}/qml.xml)
