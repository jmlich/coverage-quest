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

# UI scenario: the app runs the steps of steps/counter.steps and saves screenshots. It needs coverage-quest.
find_program(COVERAGE_QUEST coverage-quest)
if(COVERAGE_QUEST)
    add_test(NAME ui_counter
        COMMAND ${COVERAGE_QUEST} --steps ${CMAKE_CURRENT_SOURCE_DIR}/steps/counter.steps
            --shots ${CMAKE_CURRENT_BINARY_DIR}/screenshots $<TARGET_FILE:counter>)
    set_tests_properties(ui_counter PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 60
        FAIL_REGULAR_EXPRESSION "is not installed;is not a type;ReferenceError;TypeError")
endif()
