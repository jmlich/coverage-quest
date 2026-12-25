find_package(Qt6 6.10 REQUIRED COMPONENTS Test QuickTest)

# C++ unit test
qt_add_executable(tst_counter tst_counter.cpp ${PROJECT_SOURCE_DIR}/counter.cpp ${PROJECT_SOURCE_DIR}/counter.h)
target_include_directories(tst_counter PRIVATE ${PROJECT_SOURCE_DIR})
target_link_libraries(tst_counter PRIVATE Qt6::Test)
add_test(NAME tst_counter COMMAND tst_counter)

# QML tests: the components come from the same qml.qrc as in the app.
qt_add_executable(tst_qml qml/tst_qml.cpp ${PROJECT_SOURCE_DIR}/counter.cpp ${PROJECT_SOURCE_DIR}/counter.h
    ${PROJECT_SOURCE_DIR}/qml.qrc)
target_include_directories(tst_qml PRIVATE ${PROJECT_SOURCE_DIR})
target_compile_definitions(tst_qml PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml")
target_link_libraries(tst_qml PRIVATE Qt6::Qml Qt6::QuickTest)
add_test(NAME tst_qml COMMAND tst_qml)
set_tests_properties(tst_qml PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    FAIL_REGULAR_EXPRESSION "is not installed;is not a type;ReferenceError;TypeError")

# QML coverage: find_package finds coverage-quest by CMAKE_PREFIX_PATH or by its bin folder in PATH.
find_package(coverage-quest)
if(coverage-quest_FOUND)
    coverage_quest_wrap_tests(tst_qml)
    # cmake --build BUILD --target qml-coverage writes BUILD/qml.xml after ctest.
    coverage_quest_add_report(qml-coverage ${PROJECT_SOURCE_DIR} ${CMAKE_BINARY_DIR}/qml.xml)

    # UI scenario: the app runs the steps of steps/counter.steps, saves screenshots and the JUnit result.
    add_test(NAME ui_counter
        COMMAND coverage-quest::coverage-quest --hits ${COVERAGE_QUEST_HITS_DIR}
            --steps ${CMAKE_CURRENT_SOURCE_DIR}/steps/counter.steps
            --shots ${CMAKE_CURRENT_BINARY_DIR}/screenshots
            --junit ${CMAKE_CURRENT_BINARY_DIR}/junit/ui_counter.xml $<TARGET_FILE:counter>)
    set_tests_properties(ui_counter PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 60
        PASS_REGULAR_EXPRESSION "test steps: PASS"
        FAIL_REGULAR_EXPRESSION "is not installed;is not a type;ReferenceError;TypeError")
endif()
