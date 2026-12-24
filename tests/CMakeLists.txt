find_package(Qt6 6.10 REQUIRED COMPONENTS Gui Quick)

# An app with no coverage code. It gets the coverage only from the coverage-quest command.
qt_add_executable(plainapp plainapp/main.cpp)
target_link_libraries(plainapp PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick)

# Compares a Cobertura report with the // hit and // miss markers in the sources.
qt_add_executable(markercheck markercheck/main.cpp)
target_link_libraries(markercheck PRIVATE Qt6::Core)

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

    set(REPORT ${CMAKE_CURRENT_BINARY_DIR}/reports/${FEATURE}.xml)
    add_test(NAME report_${FEATURE}
        COMMAND coverage-quest-report --root ${CMAKE_CURRENT_SOURCE_DIR}/features/${FEATURE} --hits ${HITS}
            -o ${REPORT})
    set_tests_properties(report_${FEATURE} PROPERTIES FIXTURES_REQUIRED run_${FEATURE} FIXTURES_SETUP report_${FEATURE})

    add_test(NAME markers_${FEATURE}
        COMMAND markercheck ${REPORT} ${CMAKE_CURRENT_SOURCE_DIR}/features/${FEATURE})
    set_tests_properties(markers_${FEATURE} PROPERTIES FIXTURES_REQUIRED report_${FEATURE})
endforeach()
