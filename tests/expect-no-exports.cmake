# Fails when LIBRARY exports a symbol of coverage-quest's own classes.
execute_process(COMMAND ${NM} -D -C --defined-only ${LIBRARY} OUTPUT_VARIABLE SYMBOLS COMMAND_ERROR_IS_FATAL ANY)
foreach(NAME TestSteps LineCollector FileCollector StepsStarter CoverageQuestConnector readCodeLines)
    string(FIND "${SYMBOLS}" "${NAME}" FOUND)
    if(NOT FOUND EQUAL -1)
        message(FATAL_ERROR "${LIBRARY} exports ${NAME}")
    endif()
endforeach()
