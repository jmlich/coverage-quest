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

# The same checks for QML that the app loads from Qt resources (qrc) and from a QML module (qt_add_qml_module). The
# report finds the source file of a qrc URL by the end of its path.
qt_add_resources(plainapp "features"
    PREFIX "/"
    BASE features
    FILES
        features/basic/main.qml
        features/create-qml-object/main.qml
        features/create-qml-object/Other.qml
        features/imports/main.qml
        features/imports/module.mjs
        features/imports/shared.js
        features/imports/stateful.js
)

qt_add_executable(moduleapp moduleapp/main.cpp)
qt_add_qml_module(moduleapp
    URI CoverageQuestModule
    QML_FILES
        module/qml/Main.qml
        module/qml/Helper.qml
        module/qml/worker.js
)
target_link_libraries(moduleapp PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick)

function(add_coverage_test NAME ROOT)
    set(HITS ${CMAKE_CURRENT_BINARY_DIR}/hits/${NAME})
    set(REPORT ${CMAKE_CURRENT_BINARY_DIR}/reports/${NAME}.xml)
    add_test(NAME clean_${NAME} COMMAND ${CMAKE_COMMAND} -E rm -rf ${HITS})
    set_tests_properties(clean_${NAME} PROPERTIES FIXTURES_SETUP clean_${NAME})
    add_test(NAME run_${NAME} COMMAND ${COVERAGE_QUEST} --hits ${HITS} ${ARGN})
    set_tests_properties(run_${NAME} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        TIMEOUT 20
        FIXTURES_REQUIRED clean_${NAME}
        FIXTURES_SETUP run_${NAME})
    add_test(NAME report_${NAME} COMMAND coverage-quest-report --root ${ROOT} --hits ${HITS} -o ${REPORT})
    set_tests_properties(report_${NAME} PROPERTIES FIXTURES_REQUIRED run_${NAME} FIXTURES_SETUP report_${NAME})
    add_test(NAME markers_${NAME} COMMAND markercheck ${REPORT} ${ROOT})
    set_tests_properties(markers_${NAME} PROPERTIES FIXTURES_REQUIRED report_${NAME})
endfunction()

add_coverage_test(qrc_basic ${CMAKE_CURRENT_SOURCE_DIR}/features/basic $<TARGET_FILE:plainapp> qrc:/basic/main.qml)
add_coverage_test(qrc_imports ${CMAKE_CURRENT_SOURCE_DIR}/features/imports $<TARGET_FILE:plainapp>
    qrc:/imports/main.qml)
add_coverage_test(qrc_create_qml_object ${CMAKE_CURRENT_SOURCE_DIR}/features/create-qml-object
    $<TARGET_FILE:plainapp> qrc:/create-qml-object/main.qml)
add_coverage_test(module ${CMAKE_CURRENT_SOURCE_DIR}/module $<TARGET_FILE:moduleapp>)

# C++ types in QML: QML_ELEMENT, qmlRegisterType(), Q_INVOKABLE, signals, a context property, setInitialProperties().
qt_add_executable(cpptypesapp cpptypes/main.cpp)
qt_add_qml_module(cpptypesapp
    URI CppTypes
    SOURCES cpptypes/cpptypes.h
    QML_FILES cpptypes/qml/Main.qml
)
# The generated type registration includes cpptypes.h by its name.
target_include_directories(cpptypesapp PRIVATE cpptypes)
target_link_libraries(cpptypesapp PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick)
add_coverage_test(cpptypes ${CMAKE_CURRENT_SOURCE_DIR}/cpptypes/qml $<TARGET_FILE:cpptypesapp>)

# A .qrc that maps an alias to a file of another name, and a nested git repository that the report must skip.
qt_add_resources(QRCALIAS_SOURCES qrcalias/qrcalias.qrc)
target_sources(plainapp PRIVATE ${QRCALIAS_SOURCES})
add_coverage_test(qrcalias ${CMAKE_CURRENT_SOURCE_DIR}/qrcalias $<TARGET_FILE:plainapp> qrc:/qrcalias/main.qml)

# A folder with its own .git is another repository: the report leaves it out.
set(NESTED_ROOT ${CMAKE_CURRENT_BINARY_DIR}/nested-root)
file(MAKE_DIRECTORY ${NESTED_ROOT}/other/.git)
file(WRITE ${NESTED_ROOT}/Own.qml "import QtQuick\nItem {\n    width: 2 * 3\n}\n")
file(WRITE ${NESTED_ROOT}/other/Other.qml "import QtQuick\nItem {\n    width: 2 * 3\n}\n")
add_test(NAME nested_repo_report
    COMMAND coverage-quest-report --root ${NESTED_ROOT} --hits ${CMAKE_CURRENT_BINARY_DIR}/hits/qrcalias
        -o ${CMAKE_CURRENT_BINARY_DIR}/reports/nested.xml)
set_tests_properties(nested_repo_report PROPERTIES FIXTURES_REQUIRED run_qrcalias FIXTURES_SETUP nested_repo_report)
add_test(NAME nested_repo_skipped
    COMMAND ${CMAKE_COMMAND} -DREPORT=${CMAKE_CURRENT_BINARY_DIR}/reports/nested.xml -DTEXT=Other.qml
        -P ${CMAKE_CURRENT_SOURCE_DIR}/expect-not-in-report.cmake)
set_tests_properties(nested_repo_skipped PROPERTIES FIXTURES_REQUIRED nested_repo_report)

# The example project from start to end: its tests under coverage-quest, one gcovr report of C++, QML and JavaScript.
find_program(GCOVR gcovr)
if(GCOVR)
    add_test(NAME example_counter
        COMMAND ${CMAKE_COMMAND} -E env --modify PATH=path_list_prepend:$<TARGET_FILE_DIR:plainapp>
            ${PROJECT_SOURCE_DIR}/examples/counter/coverage.sh ${CMAKE_CURRENT_BINARY_DIR}/example-counter)
    set_tests_properties(example_counter PROPERTIES
        TIMEOUT 600
        PASS_REGULAR_EXPRESSION "main.qml +[0-9]+ +[0-9]+ +100%")
endif()

# find_package(coverage-quest) in a user project, from an install in the build folder.
add_test(NAME package_install
    COMMAND ${CMAKE_COMMAND} -DBUILD_DIR=${PROJECT_BINARY_DIR} -DWORK=${CMAKE_CURRENT_BINARY_DIR}/package
        -DPLAINAPP=$<TARGET_FILE:plainapp> -DMARKERCHECK=$<TARGET_FILE:markercheck>
        -DQML_DIR=${CMAKE_CURRENT_SOURCE_DIR}/features/basic -P ${CMAKE_CURRENT_SOURCE_DIR}/package.cmake)
set_tests_properties(package_install PROPERTIES TIMEOUT 120)

# Valgrind runs inside coverage-quest: the app is checked, and the hits are still written. Valgrind cannot run an
# ASan app.
find_program(VALGRIND valgrind)
if(VALGRIND AND NOT COVERAGE_QUEST_SANITIZE)
    add_coverage_test(valgrind_basic ${CMAKE_CURRENT_SOURCE_DIR}/features/basic
        ${VALGRIND} --error-exitcode=1 --leak-check=full --errors-for-leak-kinds=definite $<TARGET_FILE:plainapp>
        ${CMAKE_CURRENT_SOURCE_DIR}/features/basic/main.qml)
    set_tests_properties(run_valgrind_basic PROPERTIES TIMEOUT 300 LABELS valgrind)
endif()

add_subdirectory(steps)
add_subdirectory(steps-more)
add_subdirectory(record)
add_subdirectory(robustness)

option(COVERAGE_QUEST_VALGRIND "Add the tests under Valgrind memcheck (ctest -L valgrind)" OFF)
if(COVERAGE_QUEST_VALGRIND)
    add_subdirectory(valgrind)
endif()

# The preloaded library must export no class of its own (TestSteps, LineCollector...).
find_program(NM nm)
if(NM)
    add_test(NAME preload_exports_nothing
        COMMAND ${CMAKE_COMMAND} -DNM=${NM} -DLIBRARY=$<TARGET_FILE:coverage-quest-preload>
            -P ${CMAKE_CURRENT_SOURCE_DIR}/expect-no-exports.cmake)
endif()

# With -DCOVERAGE_QUEST_SANITIZE=ON, ctest sets the sanitizer options of every test.
if(COVERAGE_QUEST_SANITIZE)
    set(SANITIZE_ENV ${CMAKE_CURRENT_BINARY_DIR}/sanitize-env.cmake)
    file(WRITE ${SANITIZE_ENV}
        "set(ENV{LSAN_OPTIONS} \"suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan.supp:print_suppressions=0\")\n"
        "set(ENV{UBSAN_OPTIONS} \"print_stacktrace=1:halt_on_error=1\")\n")
    set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES ${SANITIZE_ENV})
endif()

# With -DCOVERAGE_QUEST_COVERAGE=ON, the hits files keep the lines of the recorder window for the own report.
if(COVERAGE_QUEST_COVERAGE)
    set(SELF_ENV ${CMAKE_CURRENT_BINARY_DIR}/self-coverage-env.cmake)
    file(WRITE ${SELF_ENV} "set(ENV{COVERAGE_QUEST_SELF} 1)\n")
    set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES ${SELF_ENV})
endif()
