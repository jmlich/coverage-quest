find_package(Qt6 6.10 REQUIRED COMPONENTS Gui Quick)

# An app with no coverage code. It gets the coverage only from the coverage-quest command.
qt_add_executable(plainapp plainapp/main.cpp)
target_link_libraries(plainapp PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick)

set(COVERAGE_QUEST $<TARGET_FILE_DIR:plainapp>/coverage-quest)

# Each folder in features/ is one QML feature: main.qml and its files mark the lines that must run (// hit) and must
# not run (// miss).
file(GLOB FEATURES LIST_DIRECTORIES true RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/features
    ${CMAKE_CURRENT_SOURCE_DIR}/features/*)
foreach(FEATURE ${FEATURES})
    set(HITS ${CMAKE_CURRENT_BINARY_DIR}/hits/${FEATURE})
    add_test(NAME clean_${FEATURE} COMMAND ${CMAKE_COMMAND} -E rm -rf ${HITS})
    set_tests_properties(clean_${FEATURE} PROPERTIES FIXTURES_SETUP clean_${FEATURE})

    add_test(NAME run_${FEATURE}
        COMMAND ${COVERAGE_QUEST} --hits ${HITS} $<TARGET_FILE:plainapp>
            ${CMAKE_CURRENT_SOURCE_DIR}/features/${FEATURE}/main.qml)
    set_tests_properties(run_${FEATURE} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 20
        FIXTURES_REQUIRED clean_${FEATURE}
        FIXTURES_SETUP run_${FEATURE})

    add_test(NAME hits_written_${FEATURE}
        COMMAND ${CMAKE_COMMAND} -DHITS=${HITS} -P ${CMAKE_CURRENT_SOURCE_DIR}/expect-hits.cmake)
    set_tests_properties(hits_written_${FEATURE} PROPERTIES FIXTURES_REQUIRED run_${FEATURE})
endforeach()
