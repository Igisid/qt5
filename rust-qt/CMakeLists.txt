cmake_minimum_required(VERSION 3.16)
project(QtRust VERSION 1.0.0 LANGUAGES C CXX)

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Prefer relocatable build-tree RUNPATHs ($ORIGIN/...) over absolute build paths.
set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)

if(APPLE)
    set(_qtrust_library_install_rpath "@loader_path")
    set(_qtrust_test_build_rpath "@loader_path/lib")
elseif(WIN32)
    set(_qtrust_library_install_rpath "")
    set(_qtrust_test_build_rpath "")
else()
    set(_qtrust_library_install_rpath "$ORIGIN")
    set(_qtrust_test_build_rpath "$ORIGIN/lib")
endif()

# ── Distribution formats ──────────────────────────────────────────────
#
# Both formats are built from the same C++ compatibility sources and the same
# Cargo-produced Rust staticlib.  They are alternative ways to consume exactly
# the same implementation; an executable must link only one of them.
option(QTRUST_BUILD_SHARED "Build the QTRust::CoreShared dynamic library" ON)
option(QTRUST_BUILD_STATIC "Build the QTRust::CoreStatic static library" ON)
option(QTRUST_BUILD_REFERENCE_EXAMPLES
       "Build the permanent core-reference example in both selected formats" ON)

if(NOT QTRUST_BUILD_SHARED AND NOT QTRUST_BUILD_STATIC)
    message(FATAL_ERROR
        "At least one of QTRUST_BUILD_SHARED / QTRUST_BUILD_STATIC must be ON")
endif()

# ── Optional test configurations ─────────────────────────────────────

option(QTRUST_ENABLE_ASAN "Enable AddressSanitizer for C++ targets" OFF)
option(QTRUST_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer for C++ targets" OFF)
option(QTRUST_ENABLE_TSAN "Enable ThreadSanitizer for C++ targets" OFF)
option(QTRUST_ENABLE_DIFFERENTIAL
       "Build differential value-semantics tests against a reference Qt 6" OFF)
set(QTRUST_REFERENCE_QT_DIR "" CACHE PATH
    "Qt 6 prefix or CMake package dir used for the differential reference executable")
option(QTRUST_FORCE_WHOLE_ARCHIVE_FALLBACK
       "Use the portable whole-archive flag form even if CMake supports LINK_LIBRARY"
       OFF)

# Sanitizer runtimes have incompatible combinations:
#   * ASan + TSan cannot be linked together.
#   * TSan + UBSan is not supported by the compiler runtimes in this project.
if(QTRUST_ENABLE_ASAN AND QTRUST_ENABLE_TSAN)
    message(FATAL_ERROR
        "QTRUST_ENABLE_ASAN and QTRUST_ENABLE_TSAN are mutually exclusive")
endif()
if(QTRUST_ENABLE_TSAN AND QTRUST_ENABLE_UBSAN)
    message(FATAL_ERROR
        "QTRUST_ENABLE_TSAN and QTRUST_ENABLE_UBSAN are mutually exclusive here")
endif()

if(MSVC AND (QTRUST_ENABLE_ASAN OR QTRUST_ENABLE_UBSAN OR QTRUST_ENABLE_TSAN))
    message(FATAL_ERROR "The sanitizer options currently require GCC or Clang")
endif()

set(_qtrust_clang_linux_sanitizer_runtimes "")

if(QTRUST_ENABLE_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_link_options(-shared-libsan)
        list(APPEND _qtrust_clang_linux_sanitizer_runtimes
            libclang_rt.asan.so)
    endif()
endif()
if(QTRUST_ENABLE_UBSAN)
    add_compile_options(-fsanitize=undefined -fno-sanitize-recover=all
                        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=undefined)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_link_options(-shared-libsan)
        list(APPEND _qtrust_clang_linux_sanitizer_runtimes
            libclang_rt.ubsan_standalone.so)
    endif()
endif()
if(QTRUST_ENABLE_TSAN)
    add_compile_options(-fsanitize=thread -fno-omit-frame-pointer)
    add_link_options(-fsanitize=thread)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_link_options(-shared-libsan)
        list(APPEND _qtrust_clang_linux_sanitizer_runtimes
            libclang_rt.tsan.so)
    endif()
endif()

# Clang on Linux defaults to the static sanitizer runtime, which cannot be
# linked into a shared library with -z defs.  -shared-libsan links the shared
# runtime DSOs instead; stage those DSOs next to libqtrust_qtcore.so so the
# library's $ORIGIN RUNPATH and the test executables' $ORIGIN/lib RUNPATH work
# without absolute paths or LD_LIBRARY_PATH.
set(_qtrust_sanitizer_runtime_files "")
if(_qtrust_clang_linux_sanitizer_runtimes)
    foreach(_qtrust_san_runtime IN LISTS _qtrust_clang_linux_sanitizer_runtimes)
        execute_process(
            COMMAND "${CMAKE_CXX_COMPILER}" "-print-file-name=${_qtrust_san_runtime}"
            OUTPUT_VARIABLE _qtrust_san_runtime_path
            OUTPUT_STRIP_TRAILING_WHITESPACE
            RESULT_VARIABLE _qtrust_san_runtime_result
        )
        if(_qtrust_san_runtime_result EQUAL 0
           AND _qtrust_san_runtime_path AND EXISTS "${_qtrust_san_runtime_path}")
            get_filename_component(_qtrust_san_runtime_abs
                "${_qtrust_san_runtime_path}" ABSOLUTE)
            list(APPEND _qtrust_sanitizer_runtime_files
                "${_qtrust_san_runtime_abs}")
        else()
            message(FATAL_ERROR
                "Clang shared sanitizer runtime '${_qtrust_san_runtime}' not found")
        endif()
    endforeach()
endif()

# ── Rust workspace / Cargo profile ────────────────────────────────────
#
# The Rust staticlibs are implementation details of the qtrust_qtcore shared
# library.  Debug CMake builds use Cargo's debug profile; Release (and an
# unspecified build type) use Cargo's release profile, matching the historical
# behavior of this tree.  QTRUST_CARGO_PROFILE may be set explicitly for
# multi-config generators.
set(RUST_WORKSPACE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(RUST_TARGET_ROOT "${RUST_WORKSPACE_DIR}/target")

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(_qtrust_default_cargo_profile debug)
else()
    set(_qtrust_default_cargo_profile release)
endif()

set(QTRUST_CARGO_PROFILE "${_qtrust_default_cargo_profile}" CACHE STRING
    "Cargo profile used for the embedded Rust qt-core runtime (debug or release)")
set_property(CACHE QTRUST_CARGO_PROFILE PROPERTY STRINGS debug release)

if(QTRUST_CARGO_PROFILE STREQUAL "debug")
    set(QTRUST_CARGO_TARGET_SUBDIR debug)
    set(QTRUST_CARGO_PROFILE_ARGS "")
elseif(QTRUST_CARGO_PROFILE STREQUAL "release")
    set(QTRUST_CARGO_TARGET_SUBDIR release)
    set(QTRUST_CARGO_PROFILE_ARGS --release)
else()
    message(FATAL_ERROR
        "QTRUST_CARGO_PROFILE must be 'debug' or 'release', got '${QTRUST_CARGO_PROFILE}'")
endif()

set(RUST_TARGET_DIR "${RUST_TARGET_ROOT}/${QTRUST_CARGO_TARGET_SUBDIR}")
set(RUST_CORE_LIB "${RUST_TARGET_DIR}/libqt_core.a")

# Ensure the Rust static archive is built with PIC so it can be linked into a
# shared library on ELF platforms.  Preserve caller-provided RUSTFLAGS.
set(_qtrust_rustflags "-C relocation-model=pic")

# Keep toolchain/registry source paths in Rust runtime strings independent of
# the build machine's home directory.  (Local crate paths are already relative
# to the Cargo workspace.)
set(_qtrust_cargo_home "$ENV{CARGO_HOME}")
if(NOT _qtrust_cargo_home AND DEFINED ENV{HOME})
    set(_qtrust_cargo_home "$ENV{HOME}/.cargo")
endif()
if(_qtrust_cargo_home AND EXISTS "${_qtrust_cargo_home}")
    get_filename_component(_qtrust_cargo_home "${_qtrust_cargo_home}" ABSOLUTE)
    string(APPEND _qtrust_rustflags
        " --remap-path-prefix=${_qtrust_cargo_home}=/cargo")
endif()
set(_qtrust_rustup_home "$ENV{RUSTUP_HOME}")
if(NOT _qtrust_rustup_home AND DEFINED ENV{HOME})
    set(_qtrust_rustup_home "$ENV{HOME}/.rustup")
endif()
if(_qtrust_rustup_home AND EXISTS "${_qtrust_rustup_home}")
    get_filename_component(_qtrust_rustup_home "${_qtrust_rustup_home}" ABSOLUTE)
    string(APPEND _qtrust_rustflags
        " --remap-path-prefix=${_qtrust_rustup_home}=/rustup")
endif()
if(DEFINED ENV{RUSTFLAGS} AND NOT "$ENV{RUSTFLAGS}" STREQUAL "")
    set(_qtrust_rustflags "$ENV{RUSTFLAGS} ${_qtrust_rustflags}")
endif()
set(QTRUST_RUSTFLAGS "${_qtrust_rustflags}" CACHE STRING
    "RUSTFLAGS passed to the Cargo build that produces libqt_core.a")

file(GLOB_RECURSE QTRUST_RUST_SOURCES CONFIGURE_DEPENDS
    "${RUST_WORKSPACE_DIR}/crates/*/src/*.rs"
    "${RUST_WORKSPACE_DIR}/crates/*/Cargo.toml"
    "${RUST_WORKSPACE_DIR}/Cargo.toml"
    "${RUST_WORKSPACE_DIR}/Cargo.lock"
)

set(QTRUST_RUST_STAMP
    "${CMAKE_CURRENT_BINARY_DIR}/.rust_built_${QTRUST_CARGO_PROFILE}")

add_custom_command(
    OUTPUT "${QTRUST_RUST_STAMP}"
    BYPRODUCTS "${RUST_CORE_LIB}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${RUST_TARGET_DIR}"
    COMMAND ${CMAKE_COMMAND} -E env "RUSTFLAGS=${QTRUST_RUSTFLAGS}"
            cargo build --manifest-path "${RUST_WORKSPACE_DIR}/Cargo.toml"
            ${QTRUST_CARGO_PROFILE_ARGS} --quiet
            --target-dir "${RUST_TARGET_ROOT}"
    COMMAND ${CMAKE_COMMAND} -E touch "${QTRUST_RUST_STAMP}"
    DEPENDS ${QTRUST_RUST_SOURCES}
    WORKING_DIRECTORY "${RUST_WORKSPACE_DIR}"
    COMMENT "Building Qt Rust libraries (qt-ffi, qt-core; ${QTRUST_CARGO_PROFILE})"
    VERBATIM
)

add_custom_target(QtRustLibs ALL
    DEPENDS "${QTRUST_RUST_STAMP}"
)

find_package(Threads REQUIRED)

set(QTRUST_QT_CORE_SOURCES
    cpp/qtcore/src/qbytearray_compat.cpp
    cpp/qtcore/src/qstring_compat.cpp
    cpp/qtcore/src/qobject_compat.cpp
    cpp/qtcore/src/qmetatype_compat.cpp
    cpp/qtcore/src/qvariant_compat.cpp
)

# ── Shared distribution: libqtrust_qtcore.so ──────────────────────────
#
# One consumer-facing DSO contains the C++ compatibility wrappers and the
# complete Rust qt-core runtime.  The Rust static archive is embedded with
# whole-archive semantics as a PRIVATE link dependency; no consumer target
# links libqt_core.a directly.

if(QTRUST_BUILD_SHARED)
add_library(qtrust_qtcore SHARED ${QTRUST_QT_CORE_SOURCES})
add_library(QTRust::CoreShared ALIAS qtrust_qtcore)
# Backward-compatible alias.  Installed packages provide the same name as an
# INTERFACE target forwarding to QTRust::CoreShared.
add_library(QTRust::Core ALIAS qtrust_qtcore)

set_target_properties(qtrust_qtcore PROPERTIES
    OUTPUT_NAME qtrust_qtcore
    EXPORT_NAME CoreShared
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    POSITION_INDEPENDENT_CODE ON
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lib"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/bin"
    INSTALL_RPATH "${_qtrust_library_install_rpath}"
    INSTALL_RPATH_USE_LINK_PATH OFF
)

if(UNIX)
    # Keep the build-tree library and staged install library on the same
    # relocatable RUNPATH (avoids CMake appending an empty build RPATH entry).
    set_target_properties(qtrust_qtcore PROPERTIES
        BUILD_WITH_INSTALL_RPATH ON
    )
endif()

if(APPLE)
    set_target_properties(qtrust_qtcore PROPERTIES
        INSTALL_NAME_DIR "@rpath"
    )
endif()

target_compile_definitions(qtrust_qtcore PRIVATE QTRUST_QT_CORE_BUILDING_LIBRARY)
target_include_directories(qtrust_qtcore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/cpp/qtcore/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(qtrust_qtcore PUBLIC cxx_std_20)
target_compile_options(qtrust_qtcore PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:Clang>:-Wall -Wextra -Wpedantic>
)

add_dependencies(qtrust_qtcore QtRustLibs)

if(_qtrust_sanitizer_runtime_files)
    foreach(_qtrust_san_runtime_file IN LISTS _qtrust_sanitizer_runtime_files)
        add_custom_command(TARGET qtrust_qtcore POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${_qtrust_san_runtime_file}"
                    "$<TARGET_FILE_DIR:qtrust_qtcore>"
            COMMENT "Staging Clang shared sanitizer runtime $(notdir ${_qtrust_san_runtime_file})"
            VERBATIM
        )
    endforeach()
endif()

# Embed the complete Rust static archive (including FFI entry points only
# referenced by downstream inline wrappers).  PRIVATE keeps the archive path
# and Cargo target directory out of the exported QTRust::Core interface.
if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.24"
   AND NOT QTRUST_FORCE_WHOLE_ARCHIVE_FALLBACK)
    target_link_libraries(qtrust_qtcore PRIVATE
        "$<LINK_LIBRARY:WHOLE_ARCHIVE,${RUST_CORE_LIB}>"
    )
elseif(MSVC)
    target_link_libraries(qtrust_qtcore PRIVATE "${RUST_CORE_LIB}")
    target_link_options(qtrust_qtcore PRIVATE "/WHOLEARCHIVE:${RUST_CORE_LIB}")
elseif(APPLE)
    target_link_libraries(qtrust_qtcore PRIVATE
        "-Wl,-force_load,${RUST_CORE_LIB}"
    )
else()
    # Raw linker flags keep this working on CMake 3.16 (the LINKER: prefix in
    # target_link_libraries was only added in CMake 4.0, and
    # $<LINK_LIBRARY:WHOLE_ARCHIVE> in 3.24).
    target_link_libraries(qtrust_qtcore PRIVATE
        "-Wl,--whole-archive"
        "${RUST_CORE_LIB}"
        "-Wl,--no-whole-archive"
    )
endif()

target_link_libraries(qtrust_qtcore PRIVATE
    Threads::Threads
    ${CMAKE_DL_LIBS}
)

if(UNIX AND NOT APPLE)
    target_link_options(qtrust_qtcore PRIVATE
        "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/cmake/QTRustCore.map"
        "LINKER:--no-undefined"
        "LINKER:-z,defs"
        "LINKER:--as-needed"
    )

    # Generate a linker map when the active linker supports GNU ld's -Map
    # option.  (Wild and some other linkers reject -Map; the build must remain
    # functional there.  GNU ld / mold are detected per configuration.)
    set(_qtrust_map_probe_src
        "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/qtrust_link_map_probe.cpp")
    set(_qtrust_map_probe_bin
        "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/qtrust_link_map_probe")
    set(_qtrust_map_probe_map
        "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/qtrust_link_map_probe.map")
    file(WRITE "${_qtrust_map_probe_src}" "int main() { return 0; }\n")
    file(REMOVE "${_qtrust_map_probe_bin}" "${_qtrust_map_probe_map}")

    separate_arguments(_qtrust_probe_cxxflags NATIVE_COMMAND
        "${CMAKE_CXX_FLAGS}")
    separate_arguments(_qtrust_probe_exeflags NATIVE_COMMAND
        "${CMAKE_EXE_LINKER_FLAGS}")
    execute_process(
        COMMAND "${CMAKE_CXX_COMPILER}" ${_qtrust_probe_cxxflags}
                "${_qtrust_map_probe_src}"
                "-Wl,-Map=${_qtrust_map_probe_map}"
                ${_qtrust_probe_exeflags}
                -o "${_qtrust_map_probe_bin}"
        RESULT_VARIABLE _qtrust_map_probe_result
        OUTPUT_QUIET
        ERROR_QUIET
    )
    if(_qtrust_map_probe_result EQUAL 0 AND EXISTS "${_qtrust_map_probe_map}")
        set(QTRUST_LINK_MAP_GENERATED ON)
        set(QTRUST_LINK_MAP_FILE
            "${CMAKE_CURRENT_BINARY_DIR}/qtrust_qtcore.map")
        target_link_options(qtrust_qtcore PRIVATE
            "LINKER:-Map=${QTRUST_LINK_MAP_FILE}"
        )
    else()
        set(QTRUST_LINK_MAP_GENERATED OFF)
        set(QTRUST_LINK_MAP_FILE "")
    endif()
    file(REMOVE "${_qtrust_map_probe_src}"
                "${_qtrust_map_probe_bin}"
                "${_qtrust_map_probe_map}")
endif()
endif() # QTRUST_BUILD_SHARED

# ── Static distribution: libqtrust_qtcore.a ──────────────────────────
#
# A CMake STATIC target alone would NOT absorb libqt_core.a: CMake archives
# only the C++ object files listed in the target.  We therefore build the C++
# compatibility objects into libqtrust_qtcore.a and, in a POST_BUILD step,
# merge the Cargo-produced Rust staticlib into that same archive with the
# archiver's MRI/ADDLIB facility.  The result is one self-contained archive:
# downstream consumers only see QTRust::CoreStatic and never learn about
# libqt_core.a, Cargo, or the Rust target directory.
#
# Both distributions embed the *same* libqt_core.a produced by the single
# QtRustLibs custom target, so there is only one Rust implementation.

if(QTRUST_BUILD_STATIC)
# Make the archive (and therefore the merge POST_BUILD step) stale whenever
# Cargo rebuilds libqt_core.a.  Without this, a Rust-only change would leave
# the previous Rust objects embedded in libqtrust_qtcore.a.
set_source_files_properties(cpp/qtcore/src/qmetatype_compat.cpp PROPERTIES
    OBJECT_DEPENDS "${QTRUST_RUST_STAMP}")

add_library(qtrust_qtcore_static STATIC ${QTRUST_QT_CORE_SOURCES})
add_library(QTRust::CoreStatic ALIAS qtrust_qtcore_static)

set_target_properties(qtrust_qtcore_static PROPERTIES
    OUTPUT_NAME qtrust_qtcore
    EXPORT_NAME CoreStatic
    POSITION_INDEPENDENT_CODE ON
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/lib"
)

# QTRUST_QT_CORE_STATIC disables __declspec(dllimport) on Windows and makes
# the public visibility annotations harmless for a static archive.  It is
# PUBLIC so installed consumers compile the headers the same way.
target_compile_definitions(qtrust_qtcore_static PUBLIC QTRUST_QT_CORE_STATIC)
target_include_directories(qtrust_qtcore_static PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/cpp/qtcore/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(qtrust_qtcore_static PUBLIC cxx_std_20)
target_compile_options(qtrust_qtcore_static PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:Clang>:-Wall -Wextra -Wpedantic>
)

add_dependencies(qtrust_qtcore_static QtRustLibs)

# System libraries required by the embedded Rust runtime must be propagated to
# the final executable for the static distribution (PRIVATE would be enough
# for the shared DSO, but not here).
target_link_libraries(qtrust_qtcore_static PUBLIC
    Threads::Threads
    ${CMAKE_DL_LIBS}
)

if(MSVC)
    set(_qtrust_ar_style "msvc")
else()
    set(_qtrust_ar_style "mri")
endif()

add_custom_command(TARGET qtrust_qtcore_static POST_BUILD
    COMMAND "${CMAKE_COMMAND}"
        "-DARCHIVE=$<TARGET_FILE:qtrust_qtcore_static>"
        "-DEXTRA_ARCHIVE=${RUST_CORE_LIB}"
        "-DAR=${CMAKE_AR}"
        "-DTOOL_STYLE=${_qtrust_ar_style}"
        "-DMRI_FILE=$<TARGET_FILE_DIR:qtrust_qtcore_static>/qtrust_static_merge.mri"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/QTRustMergeStatic.cmake"
    COMMENT "Merging Rust qt-core runtime into the C++ static archive"
    VERBATIM
)
endif() # QTRUST_BUILD_STATIC

# ── Test targets ─────────────────────────────────────────────────────

set(QTRUST_CPP_TEST_NAMES
    qbytearray_test qstring_test qdatetime_test qmetatype_test qvariant_test
    core_integration_test qobject_test runtime_state_test)

function(qtrust_test_sources out base)
    if(base STREQUAL "runtime_state_test")
        set(${out} tests/cpp/runtime_state_test.cpp
                   tests/cpp/runtime_state_peer.cpp PARENT_SCOPE)
    else()
        set(${out} tests/cpp/${base}.cpp PARENT_SCOPE)
    endif()
endfunction()

function(qtrust_add_cpp_test target link_target)
    qtrust_test_sources(sources "${ARGN}")
    add_executable(${target} ${sources})
    target_link_libraries(${target} PRIVATE ${link_target})
    target_compile_features(${target} PRIVATE cxx_std_20)
    if(link_target STREQUAL "qtrust_qtcore")
        set_target_properties(${target} PROPERTIES
            BUILD_RPATH "${_qtrust_test_build_rpath}")
    endif()
    if(BUILD_TESTING)
        add_test(NAME ${target} COMMAND ${target})
        set_tests_properties(${target} PROPERTIES LABELS "qtcore")
    endif()
endfunction()

if(QTRUST_BUILD_SHARED)
    foreach(_qtrust_test IN LISTS QTRUST_CPP_TEST_NAMES)
        qtrust_add_cpp_test(${_qtrust_test} qtrust_qtcore ${_qtrust_test})
    endforeach()
endif()

if(QTRUST_BUILD_STATIC)
    foreach(_qtrust_test IN LISTS QTRUST_CPP_TEST_NAMES)
        qtrust_add_cpp_test(${_qtrust_test}_static qtrust_qtcore_static
                            ${_qtrust_test})
    endforeach()
endif()

# Verify that test executables dynamically link libqtrust_qtcore.so and never
# a system QtCore library or the internal Rust static archive.  The Linux
# checks parse ELF dynamic sections and GNU-style SONAME/symlink layouts.
if(BUILD_TESTING AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    if(QTRUST_BUILD_SHARED)
        add_test(NAME link_dependency_check
            COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_link_dependencies.sh
                    $<TARGET_FILE:qtrust_qtcore>
                    $<TARGET_FILE:qbytearray_test>
                    $<TARGET_FILE:qstring_test>
                    $<TARGET_FILE:qmetatype_test>
                    $<TARGET_FILE:qvariant_test>
                    $<TARGET_FILE:qdatetime_test>
                    $<TARGET_FILE:qobject_test>
                    $<TARGET_FILE:core_integration_test>
                    $<TARGET_FILE:runtime_state_test>)
        set_tests_properties(link_dependency_check PROPERTIES
            LABELS "infrastructure")

        add_test(NAME dynamic_library_elf_check
            COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_dynamic_library.sh
                    $<TARGET_FILE:qtrust_qtcore>
                    "${QTRUST_LINK_MAP_FILE}")
        set_tests_properties(dynamic_library_elf_check PROPERTIES
            LABELS "infrastructure")
    endif()

    if(QTRUST_BUILD_STATIC)
        add_test(NAME static_link_dependency_check
            COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_static_dependencies.sh
                    $<TARGET_FILE:qtrust_qtcore_static>
                    $<TARGET_FILE:qbytearray_test_static>
                    $<TARGET_FILE:qstring_test_static>
                    $<TARGET_FILE:qmetatype_test_static>
                    $<TARGET_FILE:qvariant_test_static>
                    $<TARGET_FILE:qdatetime_test_static>
                    $<TARGET_FILE:qobject_test_static>
                    $<TARGET_FILE:core_integration_test_static>
                    $<TARGET_FILE:runtime_state_test_static>)
        set_tests_properties(static_link_dependency_check PROPERTIES
            LABELS "infrastructure")
    endif()

    if(NOT (QTRUST_ENABLE_ASAN OR QTRUST_ENABLE_UBSAN OR QTRUST_ENABLE_TSAN))
        # The installed consumer is built as a normal downstream project with
        # the exported target's public flags only.  Sanitized library builds
        # need their sanitizer runtime linked into the consumer, which a
        # production package deliberately does not propagate; the consumer
        # package check therefore runs in non-sanitized builds.
        if(QTRUST_BUILD_SHARED)
            add_test(NAME installed_consumer_check
                COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_installed_consumer.sh
                        --cmake ${CMAKE_COMMAND}
                        --build-dir ${CMAKE_CURRENT_BINARY_DIR}
                        --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/tests/installed_consumer
                        --dev-source-dir ${CMAKE_CURRENT_SOURCE_DIR}
                        --variant shared
                        --config $<CONFIG>)
            set_tests_properties(installed_consumer_check PROPERTIES
                LABELS "infrastructure")
        endif()

        if(QTRUST_BUILD_STATIC)
            add_test(NAME installed_static_consumer_check
                COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_installed_consumer.sh
                        --cmake ${CMAKE_COMMAND}
                        --build-dir ${CMAKE_CURRENT_BINARY_DIR}
                        --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/tests/installed_consumer
                        --dev-source-dir ${CMAKE_CURRENT_SOURCE_DIR}
                        --variant static
                        --config $<CONFIG>)
            set_tests_properties(installed_static_consumer_check PROPERTIES
                LABELS "infrastructure")
        endif()
    endif()
endif()

# ── Permanent reference application (same sources, both formats) ─────

if(QTRUST_BUILD_REFERENCE_EXAMPLES)
    add_subdirectory(examples/core-reference)
endif()

# ── Optional differential testing against a reference Qt 6 ──────────

if(QTRUST_ENABLE_DIFFERENTIAL AND QTRUST_BUILD_SHARED)
    if(QTRUST_REFERENCE_QT_DIR)
        list(PREPEND CMAKE_PREFIX_PATH "${QTRUST_REFERENCE_QT_DIR}")
    endif()
    find_package(Qt6 REQUIRED COMPONENTS Core)

    add_executable(core_value_diff_rust
        tests/differential/core_value_diff.cpp)
    target_link_libraries(core_value_diff_rust PRIVATE qtrust_qtcore)
    target_compile_features(core_value_diff_rust PRIVATE cxx_std_20)
    set_target_properties(core_value_diff_rust PROPERTIES
        BUILD_RPATH "${_qtrust_test_build_rpath}"
    )

    add_executable(core_value_diff_reference
        tests/differential/core_value_diff.cpp)
    target_compile_definitions(core_value_diff_reference PRIVATE
        QTRUST_DIFF_REFERENCE_QT=1)
    target_link_libraries(core_value_diff_reference PRIVATE Qt6::Core)
    target_compile_features(core_value_diff_reference PRIVATE cxx_std_20)

    if(BUILD_TESTING AND UNIX)
        add_test(NAME differential_core_values
            COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tests/differential/run_differential_test.sh
                    $<TARGET_FILE:core_value_diff_rust>
                    $<TARGET_FILE:core_value_diff_reference>)
        set_tests_properties(differential_core_values PROPERTIES
            LABELS "differential")
    endif()
endif()

# ── Installation / package export ────────────────────────────────────

if(QTRUST_BUILD_SHARED)
    install(TARGETS qtrust_qtcore
        EXPORT QTRustCoreTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )
endif()

if(QTRUST_BUILD_STATIC)
    install(TARGETS qtrust_qtcore_static
        EXPORT QTRustCoreTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )
endif()

# The installed tree contains the public headers and the selected
# distribution(s).  The unmerged Cargo archive (libqt_core.a) and Cargo target
# directory stay build-time implementation details; libqtrust_qtcore.a is a
# single merged archive that already contains the complete Rust runtime.
install(DIRECTORY cpp/qtcore/include/QtCore
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    PATTERN "*_test.cpp" EXCLUDE
)
install(DIRECTORY cpp/qtcore/include/qt-ffi
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

set(QTRUST_CMAKE_INSTALL_DIR "${CMAKE_INSTALL_LIBDIR}/cmake/QTRustCore")
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/QTRustCoreConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/QTRustCoreConfig.cmake"
    INSTALL_DESTINATION "${QTRUST_CMAKE_INSTALL_DIR}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/QTRustCoreConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/QTRustCoreConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/QTRustCoreConfigVersion.cmake"
    DESTINATION "${QTRUST_CMAKE_INSTALL_DIR}"
)
install(EXPORT QTRustCoreTargets
    FILE QTRustCoreTargets.cmake
    NAMESPACE QTRust::
    DESTINATION "${QTRUST_CMAKE_INSTALL_DIR}"
)

message(STATUS "")
message(STATUS "QtRust build configuration:")
message(STATUS "  Cargo profile: ${QTRUST_CARGO_PROFILE}")
message(STATUS "  Rust target dir: ${RUST_TARGET_DIR}")
message(STATUS "  Rust static archive: ${RUST_CORE_LIB}")
message(STATUS "  Include path: ${CMAKE_CURRENT_SOURCE_DIR}/cpp/qtcore/include")
message(STATUS "  Output library: ${CMAKE_CURRENT_BINARY_DIR}/lib")
message(STATUS "  Crates built: qt-ffi, qt-core")
message(STATUS "  CMake package: QTRustCore")
if(QTRUST_BUILD_SHARED)
    message(STATUS "  Shared target: QTRust::CoreShared (libqtrust_qtcore.so.1.0.0)")
endif()
if(QTRUST_BUILD_STATIC)
    message(STATUS "  Static target: QTRust::CoreStatic (libqtrust_qtcore.a, merged Rust runtime)")
endif()
if(QTRUST_BUILD_REFERENCE_EXAMPLES)
    message(STATUS "  Reference example: core_reference_shared / core_reference_static")
endif()
if(QTRUST_LINK_MAP_GENERATED)
    message(STATUS "  Linker map: ${QTRUST_LINK_MAP_FILE}")
else()
    message(STATUS "  Linker map: not generated (active linker lacks -Map support)")
endif()
if(QTRUST_ENABLE_ASAN)
    message(STATUS "  Sanitizer: AddressSanitizer (C++ targets)")
endif()
if(QTRUST_ENABLE_UBSAN)
    message(STATUS "  Sanitizer: UndefinedBehaviorSanitizer (C++ targets)")
endif()
if(QTRUST_ENABLE_TSAN)
    message(STATUS "  Sanitizer: ThreadSanitizer (C++ targets)")
endif()
if(QTRUST_ENABLE_DIFFERENTIAL)
    message(STATUS "  Differential tests: ON (reference Qt dir: ${QTRUST_REFERENCE_QT_DIR})")
endif()
message(STATUS "")
