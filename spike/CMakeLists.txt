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
