# The recorder (coverage-quest --record): a user is played, the recording must match the expected steps, and its
# replay must do the same in the app. record_steps plays the user with steps, which send events to the window;
# record_user with QTest, whose events come through the window system as from a real mouse and keyboard.
find_package(Qt6 6.10 REQUIRED COMPONENTS GuiPrivate Test)
qt_add_executable(userapp userapp.cpp)
target_link_libraries(userapp PRIVATE Qt6::Gui Qt6::GuiPrivate Qt6::Quick Qt6::Test)
qt_add_executable(paneluser paneluser.cpp)
target_link_libraries(paneluser PRIVATE Qt6::Gui Qt6::Quick Qt6::Test)

foreach(USER steps user)
    set(USERAPP_ARG)
    if(USER STREQUAL "user")
        set(USERAPP_ARG -DUSERAPP=$<TARGET_FILE:userapp>)
    endif()
    add_test(NAME record_${USER}
        COMMAND ${CMAKE_COMMAND} -DCOVERAGE_QUEST=${COVERAGE_QUEST} -DAPP=$<TARGET_FILE:plainapp> ${USERAPP_ARG}
            -DQML=${CMAKE_CURRENT_SOURCE_DIR}/record.qml -DDIR=${CMAKE_CURRENT_SOURCE_DIR}
            -DWORK=${CMAKE_CURRENT_BINARY_DIR}/${USER} -DSLOW=${COVERAGE_QUEST_SANITIZE}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/recordcheck.cmake)
    set_tests_properties(record_${USER} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LC_ALL=C.UTF-8"
        TIMEOUT 60)
endforeach()

# The window of the recorder: pick a condition, add a shot and a typed step, insert, edit, move, remove, pause.
add_test(NAME record_panel
    COMMAND ${CMAKE_COMMAND} -DCOVERAGE_QUEST=${COVERAGE_QUEST} -DAPP=$<TARGET_FILE:plainapp>
        -DUSERAPP=$<TARGET_FILE:paneluser> -DQML=${CMAKE_CURRENT_SOURCE_DIR}/record.qml
        -DDIR=${CMAKE_CURRENT_SOURCE_DIR} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/panel -DEXPECTED=panel-expected.steps
        -DCHECKS=panel-checks.steps -DSLOW=${COVERAGE_QUEST_SANITIZE} -P ${CMAKE_CURRENT_SOURCE_DIR}/recordcheck.cmake)
set_tests_properties(record_panel PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LC_ALL=C.UTF-8"
    TIMEOUT 60)
