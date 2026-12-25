find_package(Qt6 6.10 REQUIRED COMPONENTS Gui GuiPrivate Quick)

# gcov, for the report of coverage-quest itself. The .gcda files have absolute paths and libgcov locks them, so all
# processes with the preloaded library add to the same files, also with ctest -j.
if(COVERAGE_QUEST_COVERAGE)
    add_compile_options(--coverage)
    add_compile_definitions(COVERAGE_QUEST_COVERAGE)
    add_link_options(--coverage)
endif()

# The UI test-steps runner and recorder (doc/steps.md). Position-independent, so it can be linked into the
# preloaded library.
add_library(teststeps STATIC steprecorder.cpp steprecorder.h teststeps.cpp teststeps.h)
target_include_directories(teststeps PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
# The window of the recorder; its hits are left out of the hits files.
qt_add_resources(teststeps "recorder-panel" PREFIX "/coverage-quest" FILES RecorderPanel.qml
    OUTPUT_TARGETS RECORDER_PANEL_TARGETS)
# Its translations; the target update_translations runs lupdate.
find_package(Qt6 6.10 REQUIRED COMPONENTS LinguistTools)
qt_add_translations(teststeps TS_FILES i18n/coverage-quest_cs.ts SOURCES RecorderPanel.qml
    RESOURCE_PREFIX /coverage-quest/i18n
    LUPDATE_OPTIONS -no-obsolete
    IMMEDIATE_CALL
    OUTPUT_TARGETS RECORDER_TRANSLATION_TARGETS)
# Their object files go into the library too; with -fsanitize=address they are not position-independent by
# themselves.
set_target_properties(${RECORDER_PANEL_TARGETS} ${RECORDER_TRANSLATION_TARGETS} PROPERTIES
    POSITION_INDEPENDENT_CODE ON)
target_link_libraries(teststeps PUBLIC Qt6::Quick PRIVATE Qt6::GuiPrivate Qt6::QmlPrivate)
set_target_properties(teststeps PROPERTIES
    POSITION_INDEPENDENT_CODE ON
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

# The library that the coverage-quest command preloads into the app (LD_PRELOAD).
add_library(coverage-quest-preload SHARED
    linecollector.cpp
    linecollector.h
    preload.cpp
)
# The debug connector is a static plugin inside the library, so no QT_PLUGIN_PATH is needed.
target_compile_definitions(coverage-quest-preload PRIVATE QT_STATICPLUGIN)
target_link_libraries(coverage-quest-preload PRIVATE Qt6::Core Qt6::Qml Qt6::QmlPrivate Qt6::Quick teststeps)
# The library exports nothing: its classes must not replace classes of the app with the same name, such as the
# TestSteps class of libglacierapp.
target_link_options(coverage-quest-preload PRIVATE -Wl,--exclude-libs,ALL)
set_target_properties(coverage-quest-preload PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    OUTPUT_NAME coverage-quest
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${COVERAGE_QUEST_LIBDIR}
)

# The command, like valgrind: coverage-quest [--hits DIR] [--steps FILE] [--shots DIR] [--junit FILE] [--record FILE]
# APP [ARGS...]
configure_file(coverage-quest.in ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/coverage-quest @ONLY
    FILE_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)

install(TARGETS coverage-quest-preload LIBRARY DESTINATION ${COVERAGE_QUEST_LIBDIR})
install(PROGRAMS ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/coverage-quest DESTINATION ${CMAKE_INSTALL_BINDIR})

# The report: coverage-quest-report [--root DIR] [--hits DIR] [-o FILE] [--exclude REGEX]
find_package(Qt6 6.10 REQUIRED COMPONENTS QmlCompilerPrivate)
qt_add_executable(coverage-quest-report
    codelines.cpp
    codelines.h
    report.cpp
)
target_compile_definitions(coverage-quest-report PRIVATE COVERAGE_QUEST_VERSION="${PROJECT_VERSION}")
target_link_libraries(coverage-quest-report PRIVATE Qt6::Core Qt6::QmlPrivate Qt6::QmlCompilerPrivate)
install(TARGETS coverage-quest-report RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# The CMake package: find_package(coverage-quest). The build tree has the same layout as the install tree, so the
# same file works in both; a build folder in CMAKE_PREFIX_PATH or its bin folder in PATH finds it.
include(CMakePackageConfigHelpers)
set(COVERAGE_QUEST_CMAKEDIR ${CMAKE_INSTALL_LIBDIR}/cmake/coverage-quest)
configure_package_config_file(coverage-quest-config.cmake.in
    ${CMAKE_BINARY_DIR}/${COVERAGE_QUEST_CMAKEDIR}/coverage-quest-config.cmake
    INSTALL_DESTINATION ${COVERAGE_QUEST_CMAKEDIR})
write_basic_package_version_file(${CMAKE_BINARY_DIR}/${COVERAGE_QUEST_CMAKEDIR}/coverage-quest-config-version.cmake
    COMPATIBILITY SameMajorVersion)
install(FILES
    ${CMAKE_BINARY_DIR}/${COVERAGE_QUEST_CMAKEDIR}/coverage-quest-config.cmake
    ${CMAKE_BINARY_DIR}/${COVERAGE_QUEST_CMAKEDIR}/coverage-quest-config-version.cmake
    DESTINATION ${COVERAGE_QUEST_CMAKEDIR})
