# Fails when the file REPORT contains TEXT.
file(READ ${REPORT} CONTENT)
string(FIND "${CONTENT}" "${TEXT}" FOUND)
if(NOT FOUND EQUAL -1)
    message(FATAL_ERROR "${REPORT} contains ${TEXT}")
endif()
