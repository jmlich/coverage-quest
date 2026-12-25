# Records a user, compares the recording with the expected file, then replays the recording with checks.
# The user is drive.steps in APP, or USERAPP when given.
# Usage: cmake -DCOVERAGE_QUEST=PATH -DAPP=PATH [-DUSERAPP=PATH] -DQML=FILE -DDIR=SOURCE_DIR -DWORK=DIR
#     -P recordcheck.cmake
file(MAKE_DIRECTORY ${WORK})

function(run_app)
    execute_process(COMMAND ${ARGN} ${QML}
        RESULT_VARIABLE RESULT
        OUTPUT_VARIABLE OUT
        ERROR_VARIABLE OUT
        TIMEOUT 20)
    message("${OUT}")
    if(NOT RESULT STREQUAL "0" OR (ARGN MATCHES "--steps" AND NOT OUT MATCHES "test steps: PASS"))
        message(FATAL_ERROR "the app failed: ${RESULT}")
    endif()
endfunction()

# A long press takes a little longer or shorter each time.
function(read_steps FILE VARIABLE)
    file(READ ${FILE} TEXT)
    string(REGEX REPLACE "(hold [0-9]+ [0-9]+) [0-9]+" "\\1 MS" TEXT "${TEXT}")
    set(${VARIABLE} "${TEXT}" PARENT_SCOPE)
endfunction()

if(DEFINED USERAPP)
    run_app(${COVERAGE_QUEST} --hits ${WORK}/hits --record ${WORK}/recorded.steps ${USERAPP})
else()
    run_app(${CMAKE_COMMAND} -E env COVERAGE_QUEST_RECORD=${WORK}/recorded.steps
        ${COVERAGE_QUEST} --hits ${WORK}/hits --steps ${DIR}/drive.steps ${APP})
endif()
read_steps(${WORK}/recorded.steps RECORDED)
read_steps(${DIR}/expected.steps EXPECTED)
if(NOT RECORDED STREQUAL EXPECTED)
    message(FATAL_ERROR "the recording differs from expected.steps:\n${RECORDED}")
endif()

file(READ ${WORK}/recorded.steps RECORDED)
file(READ ${DIR}/checks.steps CHECKS)
file(WRITE ${WORK}/replay.steps "${RECORDED}${CHECKS}")
run_app(${COVERAGE_QUEST} --hits ${WORK}/hits --steps ${WORK}/replay.steps ${APP})
