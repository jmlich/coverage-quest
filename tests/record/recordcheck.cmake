# Records a user, compares the recording with the expected file, then replays the recording with checks.
# The user is drive.steps in APP, or USERAPP when given.
# EXPECTED and CHECKS are files in DIR (default: expected.steps and checks.steps).
# WRAP is a command line that goes before the app, as valgrind with its options.
# Usage: cmake -DCOVERAGE_QUEST=PATH -DAPP=PATH [-DUSERAPP=PATH] -DQML=FILE -DDIR=SOURCE_DIR -DWORK=DIR
#     [-DEXPECTED=FILE] [-DCHECKS=FILE] [-DSLOW=ON] [-DWRAP=COMMAND] -P recordcheck.cmake
file(MAKE_DIRECTORY ${WORK})
# The recorder continues a steps file that is there.
file(GLOB OLD_STEPS ${WORK}/*.steps)
if(OLD_STEPS)
    file(REMOVE ${OLD_STEPS})
endif()
if(NOT DEFINED EXPECTED)
    set(EXPECTED expected.steps)
endif()
if(NOT DEFINED CHECKS)
    set(CHECKS checks.steps)
endif()
set(TIMEOUT 20)
if(DEFINED WRAP)
    separate_arguments(WRAP UNIX_COMMAND "${WRAP}")
    set(TIMEOUT 600)
endif()

function(run_app)
    execute_process(COMMAND ${ARGN} ${QML}
        WORKING_DIRECTORY ${WORK}
        RESULT_VARIABLE RESULT
        OUTPUT_VARIABLE OUT
        ERROR_VARIABLE OUT
        TIMEOUT ${TIMEOUT})
    message("${OUT}")
    if(NOT RESULT STREQUAL "0" OR (ARGN MATCHES "--steps" AND NOT OUT MATCHES "test steps: PASS"))
        message(FATAL_ERROR "the app failed: ${RESULT}")
    endif()
endfunction()

# A long press takes a little longer or shorter each time.
function(read_steps FILE VARIABLE)
    file(READ ${FILE} TEXT)
    string(REGEX REPLACE "(hold [0-9]+ [0-9]+) [0-9]+" "\\1 MS" TEXT "${TEXT}")
    # A sanitizer or Valgrind run is slow: the steps that play the user pause longer, and the recorder adds wait steps.
    if(SLOW)
        string(REGEX REPLACE "wait [0-9]+\n" "" TEXT "${TEXT}")
    endif()
    set(${VARIABLE} "${TEXT}" PARENT_SCOPE)
endfunction()

if(DEFINED USERAPP)
    run_app(${COVERAGE_QUEST} --hits ${WORK}/hits --record ${WORK}/recorded.steps ${WRAP} ${USERAPP})
else()
    run_app(${CMAKE_COMMAND} -E env COVERAGE_QUEST_RECORD=${WORK}/recorded.steps
        ${COVERAGE_QUEST} --hits ${WORK}/hits --steps ${DIR}/drive.steps ${WRAP} ${APP})
endif()
read_steps(${WORK}/recorded.steps RECORDED)
read_steps(${DIR}/${EXPECTED} EXPECTED_TEXT)
if(NOT RECORDED STREQUAL EXPECTED_TEXT)
    message(FATAL_ERROR "the recording differs from ${EXPECTED}:\n${RECORDED}")
endif()

file(READ ${WORK}/recorded.steps RECORDED)
file(READ ${DIR}/${CHECKS} CHECKS_TEXT)
file(WRITE ${WORK}/replay.steps "${RECORDED}${CHECKS_TEXT}")
run_app(${COVERAGE_QUEST} --hits ${WORK}/hits --steps ${WORK}/replay.steps ${WRAP} ${APP})
