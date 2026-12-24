# The library that the coverage-quest command preloads into the app (LD_PRELOAD).
add_library(coverage-quest-preload SHARED
    linecollector.cpp
    linecollector.h
    preload.cpp
)
# The debug connector is a static plugin inside the library, so no QT_PLUGIN_PATH is needed.
target_compile_definitions(coverage-quest-preload PRIVATE QT_STATICPLUGIN)
target_link_libraries(coverage-quest-preload PRIVATE Qt6::Core Qt6::Qml Qt6::QmlPrivate)
set_target_properties(coverage-quest-preload PROPERTIES
    OUTPUT_NAME coverage-quest
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${COVERAGE_QUEST_LIBDIR}
)

# The command, like valgrind: coverage-quest [--hits DIR] APP [ARGS...]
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
