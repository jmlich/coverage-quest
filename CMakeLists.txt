cmake_minimum_required(VERSION 3.19)

project(coverage-quest VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Qml QmlPrivate)
qt_standard_project_setup(REQUIRES 6.10)

# The wrapper finds the preloaded library relative to its own folder, in the build tree as after install.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_BINDIR})
set(COVERAGE_QUEST_LIBDIR ${CMAKE_INSTALL_LIBDIR}/coverage-quest)

add_subdirectory(src)

option(BUILD_TESTING "Build the tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
