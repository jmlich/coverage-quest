# The UI test steps, run by the coverage-quest command on plainapp with steps.qml.
function(add_steps_test NAME)
    add_test(NAME ${NAME}
        COMMAND ${COVERAGE_QUEST} --hits ${CMAKE_CURRENT_BINARY_DIR}/hits --steps ${CMAKE_CURRENT_SOURCE_DIR}/${NAME}.steps
            --shots ${CMAKE_CURRENT_BINARY_DIR}/shots $<TARGET_FILE:plainapp> ${CMAKE_CURRENT_SOURCE_DIR}/steps.qml)
    set_tests_properties(${NAME} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;${ARGN}"
        TIMEOUT 30)
endfunction()

add_steps_test(steps-pass)
add_steps_test(steps-expect-fails)
add_steps_test(steps-waitfor-fails)
set_tests_properties(steps-expect-fails steps-waitfor-fails PROPERTIES WILL_FAIL TRUE)
# touch creates the file at the path, as a screenshot program would
add_steps_test(steps-shot-command COVERAGE_QUEST_SHOT_COMMAND=touch)

add_test(NAME steps-shot-saved
    COMMAND ${CMAKE_COMMAND} -E md5sum ${CMAKE_CURRENT_BINARY_DIR}/shots/form.png
        ${CMAKE_CURRENT_BINARY_DIR}/shots/by-command.png)
set_tests_properties(steps-shot-saved PROPERTIES DEPENDS "steps-pass;steps-shot-command")
