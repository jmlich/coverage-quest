# Runs a command and checks its exit code and its output; a hang counts as a failure.
# Usage: cmake -DEXIT=CODE [-DOUTPUT=REGEX] [-DMAX_SECONDS=S] -P runcheck.cmake -- COMMAND [ARGS...]
# With -DJUNIT=FILE -DJUNIT_REGEX=REGEX, the command must write FILE and it must match REGEX; with -DXMLLINT=PATH,
# xmllint checks that FILE is well-formed XML.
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

if(DEFINED JUNIT)
    file(REMOVE ${JUNIT})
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
if(DEFINED JUNIT)
    if(NOT EXISTS ${JUNIT})
        message(FATAL_ERROR "no JUnit file: ${JUNIT}")
    endif()
    file(READ ${JUNIT} XML)
    message("${XML}")
    if(NOT XML MATCHES "${JUNIT_REGEX}")
        message(FATAL_ERROR "the JUnit file does not match: ${JUNIT_REGEX}")
    endif()
    if(XMLLINT)
        execute_process(COMMAND ${XMLLINT} --noout ${JUNIT} RESULT_VARIABLE LINT_RESULT)
        if(NOT LINT_RESULT EQUAL 0)
            message(FATAL_ERROR "xmllint failed on ${JUNIT}")
        endif()
    endif()
endif()
