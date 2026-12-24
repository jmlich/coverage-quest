# Runs a command and checks its exit code and its output; a hang counts as a failure.
# Usage: cmake -DEXIT=CODE [-DOUTPUT=REGEX] [-DMAX_SECONDS=S] -P runcheck.cmake -- COMMAND [ARGS...]
set(COMMAND)
set(AFTER_DASHES FALSE)
math(EXPR LAST "${CMAKE_ARGC} - 1")
foreach(I RANGE ${LAST})
    if(AFTER_DASHES)
        list(APPEND COMMAND "${CMAKE_ARGV${I}}")
    elseif(CMAKE_ARGV${I} STREQUAL "--")
        set(AFTER_DASHES TRUE)
    endif()
endforeach()
if(NOT DEFINED MAX_SECONDS)
    set(MAX_SECONDS 20)
endif()

execute_process(COMMAND ${COMMAND}
    RESULT_VARIABLE RESULT
    OUTPUT_VARIABLE OUT
    ERROR_VARIABLE OUT
    TIMEOUT ${MAX_SECONDS})
message("${OUT}")
if(NOT "${RESULT}" STREQUAL "${EXIT}")
    message(FATAL_ERROR "exit code: ${RESULT}, expected: ${EXIT}")
endif()
if(DEFINED OUTPUT AND NOT OUT MATCHES "${OUTPUT}")
    message(FATAL_ERROR "the output does not match: ${OUTPUT}")
endif()
