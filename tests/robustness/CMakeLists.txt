# Edge cases: how the app ends, engines, paths, the wrapper, the report options. Each case is one test.

# Loads QML in the way its first argument names (see robustapp/main.cpp).
qt_add_executable(robustapp robustapp/main.cpp)
target_link_libraries(robustapp PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick)
# qrc:/Main.qml and qrc:/Helper.qml; the report root qml/dup has another Main.qml
qt_add_resources(robustapp "dup"
    PREFIX "/"
    BASE qml/dup/app
    FILES
        qml/dup/app/Main.qml
        qml/dup/app/Helper.qml
)

set(QML ${CMAKE_CURRENT_SOURCE_DIR}/qml)
# add_coverage_test writes its reports there; coverage-quest-report does not create the folder of -o.
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/reports)

# The app ends without deleting its engine, or with Qt.exit().
add_coverage_test(robust_exit ${QML}/end $<TARGET_FILE:robustapp> exit ${QML}/end/Robust.qml)
add_coverage_test(robust_leak_quit ${QML}/end $<TARGET_FILE:robustapp> leak-quit ${QML}/end/Robust.qml)
# Both leak the engine on purpose.
set_tests_properties(run_robust_exit run_robust_leak_quit PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;ASAN_OPTIONS=detect_leaks=0")

# Other ways to create an engine.
add_coverage_test(robust_view ${QML}/end $<TARGET_FILE:robustapp> view ${QML}/end/Robust.qml)
add_coverage_test(robust_component ${QML}/end $<TARGET_FILE:robustapp> component ${QML}/end/Robust.qml)
add_coverage_test(robust_two_seq ${QML}/end $<TARGET_FILE:robustapp> two-seq ${QML}/end/Robust.qml)
add_coverage_test(robust_two_parallel ${QML}/end $<TARGET_FILE:robustapp> two-parallel ${QML}/end/Robust.qml)

# .import in a .js file, an .mjs importing an .mjs, a module with a qmldir and a .js resource.
add_coverage_test(robust_imports ${QML}/imports $<TARGET_FILE:plainapp> ${QML}/imports/main.qml)
set_tests_properties(run_robust_imports PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML_IMPORT_PATH=${QML}/imports/modules")

set(ROBUST_CASES
    sigterm
    worker_sigterm
    qt_exit
    two_engines
    unicode_paths
    symlink_app
    symlink_root
    symlink_loop
    syntax_error
    load_error
    qrc_ambiguous
    exclude
    exclude_invalid
    root_is_build
    parallel
    same_pid
    wrapper_preload
    wrapper_hits_no_value
    wrapper_no_app
    wrapper_args
    wrapper_outer_dir
    hits_empty
    hits_missing
    large
)
foreach(CASE ${ROBUST_CASES})
    add_test(NAME robust_${CASE}
        COMMAND ${CMAKE_COMMAND} -E env
            COVERAGE_QUEST=${COVERAGE_QUEST}
            LIBRARY=$<TARGET_FILE:coverage-quest-preload>
            REPORT_TOOL=$<TARGET_FILE:coverage-quest-report>
            MARKERCHECK=$<TARGET_FILE:markercheck>
            PLAINAPP=$<TARGET_FILE:plainapp>
            ROBUSTAPP=$<TARGET_FILE:robustapp>
            SOURCE=${CMAKE_CURRENT_SOURCE_DIR}
            WORK=${CMAKE_CURRENT_BINARY_DIR}/work/${CASE}
            ${CMAKE_CURRENT_SOURCE_DIR}/robust.sh ${CASE})
    set_tests_properties(robust_${CASE} PROPERTIES TIMEOUT 120 SKIP_RETURN_CODE 77)
endforeach()
