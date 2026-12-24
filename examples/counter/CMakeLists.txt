cmake_minimum_required(VERSION 3.19)

project(counter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.10)

# C++ coverage with gcov; the QML coverage needs no build option.
option(ENABLE_COVERAGE "Build with gcov coverage" OFF)
if(ENABLE_COVERAGE)
    add_compile_options(--coverage)
    add_link_options(--coverage)
endif()

qt_add_executable(counter main.cpp counter.cpp counter.h qml.qrc)
target_link_libraries(counter PRIVATE Qt6::Gui Qt6::Qml Qt6::Quick)

option(BUILD_TESTING "Build the tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    add_subdirectory(tests)
endif()
