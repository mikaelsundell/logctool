# Copyright 2022-present Contributors to the logctool project.
# SPDX-License-Identifier: BSD-3-Clause
# https://github.com/mikaelsundell/logctool

cmake_minimum_required (VERSION 3.23)
set (project_name "logctool")

project ("${project_name} project")

# imath
find_package (Imath CONFIG REQUIRED)
find_package (OpenImageIO CONFIG REQUIRED)
find_package (OpenColorIO 2.5 CONFIG REQUIRED)

# package
add_library (logccolor STATIC colorspace.cpp gamma.cpp)
target_include_directories (logccolor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries (logccolor PUBLIC OpenColorIO::OpenColorIO)
target_compile_features (logccolor PUBLIC cxx_std_14)

add_executable (${project_name} "logctool.cpp")
target_link_libraries (${project_name}
    PRIVATE
        logccolor
        Imath::Imath
        OpenImageIO::OpenImageIO
        OpenColorIO::OpenColorIO
)

set_property (TARGET ${project_name} PROPERTY CXX_STANDARD 14)

# Refresh data even when only a config changes and no source is recompiled.
add_custom_target (logctool_resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/fonts $<TARGET_FILE_DIR:${project_name}>/fonts
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/resources $<TARGET_FILE_DIR:${project_name}>/resources
    COMMENT "Copying logctool fonts and resources"
)
add_dependencies (${project_name} logctool_resources)

install (TARGETS ${project_name}
    RUNTIME DESTINATION bin
)

install (DIRECTORY ${CMAKE_SOURCE_DIR}/fonts
    DESTINATION bin
)

install (DIRECTORY ${CMAKE_SOURCE_DIR}/resources
    DESTINATION bin
)

include (CTest)
if (BUILD_TESTING)
    add_executable (logccolor_tests tests/color_tests.cpp)
    target_link_libraries (logccolor_tests PRIVATE logccolor OpenImageIO::OpenImageIO)
    add_test (NAME color_transforms COMMAND logccolor_tests
        ${CMAKE_CURRENT_SOURCE_DIR}/resources)
    find_program (OCIOCHECK_EXECUTABLE NAMES ociocheck HINTS "${OpenColorIO_DIR}/../../../bin")
    if (OCIOCHECK_EXECUTABLE)
        add_test (NAME ocio_config COMMAND ${OCIOCHECK_EXECUTABLE} --iconfig
            ${CMAKE_CURRENT_SOURCE_DIR}/resources/configs/studio-config-v4.0.0_aces-v2.0_ocio-v2.5.ocio)
    endif ()
    find_package (Python3 COMPONENTS Interpreter)
    find_program (OIIOTOOL_EXECUTABLE NAMES oiiotool HINTS "${OpenImageIO_DIR}/../../../bin")
    if (Python3_Interpreter_FOUND AND OIIOTOOL_EXECUTABLE)
        add_test (NAME chart_outputs COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/chart_tests.py
            $<TARGET_FILE:${project_name}> ${CMAKE_CURRENT_SOURCE_DIR} ${OIIOTOOL_EXECUTABLE}
            $<TARGET_FILE:logccolor_tests>)
    endif ()
endif ()
