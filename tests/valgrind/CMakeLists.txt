# The library, the steps runner, the recorder and the report tool under Valgrind memcheck (-DCOVERAGE_QUEST_VALGRIND=ON,
# ctest -L valgrind). Invalid reads and writes and definite leaks fail the test. Slow: a subset of the other tests.
find_program(VALGRIND valgrind REQUIRED)
if(COVERAGE_QUEST_SANITIZE)
    message(FATAL_ERROR "Valgrind cannot run an ASan build: use COVERAGE_QUEST_VALGRIND in another build folder")
endif()
set(TESTS ${PROJECT_SOURCE_DIR}/tests)
set(HITS ${CMAKE_CURRENT_BINARY_DIR}/hits)
set(MEMCHECK ${VALGRIND} --error-exitcode=1 --leak-check=full --errors-for-leak-kinds=definite --num-callers=30
    --suppressions=${CMAKE_CURRENT_SOURCE_DIR}/valgrind.supp)

# add_valgrind_test(NAME COMMAND...): Valgrind goes inside coverage-quest, before the app. The code that the JIT of
# QRegularExpression writes gives false errors.
function(add_valgrind_test NAME)
    add_test(NAME valgrind_${NAME} COMMAND ${ARGN})
    set_tests_properties(valgrind_${NAME} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LC_ALL=C.UTF-8;QT_ENABLE_REGEXP_JIT=0"
        LABELS valgrind
        TIMEOUT 600)
endfunction()

# Each QML feature
file(GLOB FEATURES LIST_DIRECTORIES true RELATIVE ${TESTS}/features ${TESTS}/features/*)
foreach(FEATURE ${FEATURES})
    add_valgrind_test(${FEATURE} ${COVERAGE_QUEST} --hits ${HITS}/${FEATURE} ${MEMCHECK} $<TARGET_FILE:plainapp>
        ${TESTS}/features/${FEATURE}/main.qml)
endforeach()
add_valgrind_test(module ${COVERAGE_QUEST} --hits ${HITS}/module ${MEMCHECK} $<TARGET_FILE:moduleapp>)
add_valgrind_test(cpptypes ${COVERAGE_QUEST} --hits ${HITS}/cpptypes ${MEMCHECK} $<TARGET_FILE:cpptypesapp>)
add_valgrind_test(two_engines ${COVERAGE_QUEST} --hits ${HITS}/two_engines ${MEMCHECK} $<TARGET_FILE:robustapp>
    two-parallel ${TESTS}/robustness/qml/end/Robust.qml)

# The report tool on the hits of the features test
add_valgrind_test(report ${MEMCHECK} $<TARGET_FILE:coverage-quest-report> --root ${TESTS}/features/basic
    --hits ${HITS}/basic -o ${CMAKE_CURRENT_BINARY_DIR}/basic.xml)
set_tests_properties(valgrind_report PROPERTIES DEPENDS valgrind_basic)

# The steps runner
function(add_valgrind_steps NAME STEPS QML)
    add_valgrind_test(${NAME} ${COVERAGE_QUEST} --hits ${HITS}/steps --steps ${STEPS}
        --shots ${CMAKE_CURRENT_BINARY_DIR}/shots ${MEMCHECK} $<TARGET_FILE:plainapp> ${QML})
endfunction()
add_valgrind_steps(steps ${TESTS}/steps/steps-pass.steps ${TESTS}/steps/steps.qml)
add_valgrind_steps(steps_controls ${TESTS}/steps-more/controls.steps ${TESTS}/steps-more/controls.qml)
add_valgrind_steps(steps_lookup ${TESTS}/steps-more/lookup.steps ${TESTS}/steps-more/lookup.qml)
add_valgrind_steps(steps_zoom ${TESTS}/steps-more/zoom.steps ${TESTS}/steps-more/zoom.qml)

# The recorder, with the steps that play the user, and with the recorder window driven by paneluser
# with the checks of the record tests, each in a folder of its own: the recorder continues a steps file that is there
list(JOIN MEMCHECK " " MEMCHECK_LINE)
add_valgrind_test(record ${CMAKE_COMMAND} -DCOVERAGE_QUEST=${COVERAGE_QUEST} -DAPP=$<TARGET_FILE:plainapp>
    -DQML=${TESTS}/record/record.qml -DDIR=${TESTS}/record -DWORK=${CMAKE_CURRENT_BINARY_DIR}/record -DSLOW=ON
    -DWRAP=${MEMCHECK_LINE} -P ${TESTS}/record/recordcheck.cmake)
add_valgrind_test(record_panel ${CMAKE_COMMAND} -DCOVERAGE_QUEST=${COVERAGE_QUEST} -DAPP=$<TARGET_FILE:plainapp>
    -DUSERAPP=$<TARGET_FILE:paneluser> -DQML=${TESTS}/record/record.qml -DDIR=${TESTS}/record
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}/record_panel -DEXPECTED=panel-expected.steps -DCHECKS=panel-checks.steps
    -DSLOW=ON -DWRAP=${MEMCHECK_LINE} -P ${TESTS}/record/recordcheck.cmake)
