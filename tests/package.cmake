# Installs coverage-quest to WORK/prefix, then builds and tests the user project tests/package with find_package and
# checks its QML report against the // hit and // miss markers of QML_DIR.
# Usage: cmake -DBUILD_DIR=... -DWORK=... -DPLAINAPP=... -DMARKERCHECK=... -DQML_DIR=... -P package.cmake
file(REMOVE_RECURSE ${WORK})
execute_process(COMMAND ${CMAKE_COMMAND} --install ${BUILD_DIR} --prefix ${WORK}/prefix COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${CMAKE_COMMAND} -S ${CMAKE_CURRENT_LIST_DIR}/package -B ${WORK}/build
    -DCMAKE_PREFIX_PATH=${WORK}/prefix -DPLAINAPP=${PLAINAPP} -DQML_DIR=${QML_DIR}
    COMMAND_ERROR_IS_FATAL ANY)

# The package must come from the install tree, not from the build tree.
file(STRINGS ${WORK}/build/CMakeCache.txt FOUND_DIR REGEX "^coverage-quest_DIR:")
if(NOT FOUND_DIR MATCHES "=${WORK}/prefix/")
    message(FATAL_ERROR "coverage-quest is not from the install tree: ${FOUND_DIR}")
endif()

execute_process(COMMAND ${CMAKE_CTEST_COMMAND} --test-dir ${WORK}/build --output-on-failure COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${CMAKE_COMMAND} --build ${WORK}/build --target qml-report COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND ${MARKERCHECK} ${WORK}/build/qml.xml ${QML_DIR} COMMAND_ERROR_IS_FATAL ANY)
