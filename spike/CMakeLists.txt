cmake_minimum_required(VERSION 3.19)

project(coverage-quest-spike LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Qml QmlPrivate Quick)

qt_standard_project_setup(REQUIRES 6.10)

qt_add_executable(spike
    main.cpp
    linecollector.cpp
    linecollector.h
)

target_link_libraries(spike
    PRIVATE
        Qt6::Core
        Qt6::Qml
        Qt6::QmlPrivate
        Qt6::Quick
)

# Each fixture folder is one test: main.qml marks the lines that must and must not run.
enable_testing()
file(GLOB FIXTURES LIST_DIRECTORIES true RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/fixtures ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/*)
foreach(FIXTURE ${FIXTURES})
    add_test(NAME fixture_${FIXTURE} COMMAND spike ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/${FIXTURE}/main.qml)
    set_tests_properties(fixture_${FIXTURE} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endforeach()

# The basic fixture loaded from Qt resources (qrc), as apps without a QML module do.
qt_add_resources(spike "fixtures"
    PREFIX "/"
    FILES
        fixtures/basic/main.qml
)
add_test(NAME qrc_basic COMMAND spike qrc:/fixtures/basic/main.qml --sources ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/basic)
set_tests_properties(qrc_basic PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# The same runner with a QML module: qmlcachegen precompiles the QML and compiles typed functions to C++.
qt_add_executable(spike-aot
    main.cpp
    linecollector.cpp
    linecollector.h
)
qt_add_qml_module(spike-aot
    URI SpikeAot
    QML_FILES
        aot/Main.qml
)
target_link_libraries(spike-aot
    PRIVATE
        Qt6::Core
        Qt6::Qml
        Qt6::QmlPrivate
        Qt6::Quick
)
add_test(NAME aot_module COMMAND spike-aot qrc:/qt/qml/SpikeAot/aot/Main.qml --sources ${CMAKE_CURRENT_SOURCE_DIR}/aot)
set_tests_properties(aot_module PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Q6: the same fixtures in an unchanged app, with the line collector preloaded (LD_PRELOAD). The spike then compares
# the hits file with the markers.
qt_add_executable(plainapp plainapp/main.cpp)
target_link_libraries(plainapp PRIVATE Qt6::Gui Qt6::Qml)

add_library(coverage-quest-preload SHARED preload/preload.cpp linecollector.cpp linecollector.h)
target_compile_definitions(coverage-quest-preload PRIVATE QT_STATICPLUGIN)
target_link_libraries(coverage-quest-preload PRIVATE Qt6::Core Qt6::Qml Qt6::QmlPrivate)

foreach(FIXTURE ${FIXTURES})
    set(HITS ${CMAKE_CURRENT_BINARY_DIR}/preload-${FIXTURE}.hits)
    add_test(NAME preload_run_${FIXTURE}
        COMMAND ${CMAKE_COMMAND} -E env --unset=QT_QPA_PLATFORM QT_QPA_PLATFORM=offscreen
            LD_PRELOAD=$<TARGET_FILE:coverage-quest-preload> COVERAGE_QUEST_OUTPUT=${HITS}
            $<TARGET_FILE:plainapp> ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/${FIXTURE}/main.qml)
    set_tests_properties(preload_run_${FIXTURE} PROPERTIES TIMEOUT 10 FIXTURES_SETUP preload_${FIXTURE})
    add_test(NAME preload_check_${FIXTURE}
        COMMAND spike ${CMAKE_CURRENT_SOURCE_DIR}/fixtures/${FIXTURE}/main.qml --hits ${HITS})
    set_tests_properties(preload_check_${FIXTURE} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        FIXTURES_REQUIRED preload_${FIXTURE})
endforeach()
