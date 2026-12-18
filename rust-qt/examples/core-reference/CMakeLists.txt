# Copyright (c) 2026 Qt Rust Reimplementation Project
# SPDX-License-Identifier: MPL-2.0
#
# Permanent Qt Core reference application.
#
# The same sources are compiled into core_reference_shared (linked to
# QTRust::CoreShared) and core_reference_static (linked to QTRust::CoreStatic).
# This directory also works as a standalone downstream project: when the
# targets are not already present, the installed QTRustCore package is used.

cmake_minimum_required(VERSION 3.16)
project(QTRustCoreReference LANGUAGES CXX)

if(NOT TARGET QTRust::CoreShared AND NOT TARGET QTRust::CoreStatic)
    find_package(QTRustCore CONFIG REQUIRED)
endif()

set(CORE_REFERENCE_SOURCES
    main.cpp
    tests/bytearray_tests.cpp
    tests/string_tests.cpp
    tests/metatype_tests.cpp
    tests/variant_tests.cpp
    tests/datetime_tests.cpp
    tests/object_tests.cpp
)

if(TARGET QTRust::CoreShared)
    add_executable(core_reference_shared ${CORE_REFERENCE_SOURCES})
    target_link_libraries(core_reference_shared PRIVATE QTRust::CoreShared)
    target_compile_features(core_reference_shared PRIVATE cxx_std_20)
    set_target_properties(core_reference_shared PROPERTIES
        BUILD_RPATH "$ORIGIN/../lib"
    )
    if(BUILD_TESTING)
        add_test(NAME core_reference_shared_run COMMAND core_reference_shared)
        set_tests_properties(core_reference_shared_run PROPERTIES
            LABELS "reference")
    endif()
endif()

if(TARGET QTRust::CoreStatic)
    add_executable(core_reference_static ${CORE_REFERENCE_SOURCES})
    target_link_libraries(core_reference_static PRIVATE QTRust::CoreStatic)
    target_compile_features(core_reference_static PRIVATE cxx_std_20)
    if(BUILD_TESTING)
        add_test(NAME core_reference_static_run COMMAND core_reference_static)
        set_tests_properties(core_reference_static_run PROPERTIES
            LABELS "reference")
    endif()
endif()

if(TARGET core_reference_shared AND TARGET core_reference_static
   AND BUILD_TESTING AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_test(NAME core_reference_parity_check
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/compare_core_reference_output.sh
                $<TARGET_FILE:core_reference_shared>
                $<TARGET_FILE:core_reference_static>)
    set_tests_properties(core_reference_parity_check PROPERTIES
        LABELS "reference")
endif()
