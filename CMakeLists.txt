cmake_minimum_required(VERSION 3.25)

project(coverage-quest VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Qml QmlPrivate)
qt_standard_project_setup(REQUIRES 6.10)

# The wrapper finds the preloaded library relative to its own folder, in the build tree as after install.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_BINDIR})
set(COVERAGE_QUEST_LIBDIR ${CMAKE_INSTALL_LIBDIR}/coverage-quest)

# Checks coverage-quest itself: the library, the report tool and the test apps are built with ASan and UBSan.
option(COVERAGE_QUEST_SANITIZE "Build with -fsanitize=address,undefined" OFF)
if(COVERAGE_QUEST_SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
    add_link_options(-fsanitize=address,undefined)
endif()

add_subdirectory(src)

option(BUILD_TESTING "Build the tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
