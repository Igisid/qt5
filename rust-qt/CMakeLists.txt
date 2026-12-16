cmake_minimum_required(VERSION 3.16)
project(QtRust LANGUAGES C CXX)

# Rust workspace path
set(RUST_WORKSPACE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
set(RUST_TARGET_DIR "${RUST_WORKSPACE_DIR}/target/release")

# Build all Rust crates
add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/lib/.rust_built"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/lib"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${RUST_TARGET_DIR}"
    COMMAND cargo build --manifest-path "${RUST_WORKSPACE_DIR}/Cargo.toml"
            --quiet --release
            --target-dir "${RUST_WORKSPACE_DIR}/target"
    COMMAND ${CMAKE_COMMAND} -E touch
            "${CMAKE_CURRENT_BINARY_DIR}/lib/.rust_built"
    WORKING_DIRECTORY "${RUST_WORKSPACE_DIR}"
    COMMENT "Building Qt Rust libraries (qt-ffi, qt-core, qt-object)..."
    VERBATIM
)

add_custom_target(QtRustLibs ALL
    DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/lib/.rust_built"
)

# C++ compatibility library
add_library(qtrust_qtcore STATIC
    cpp/qtcore/src/qbytearray_compat.cpp
    cpp/qtcore/src/qstring_compat.cpp
    cpp/qtcore/src/qobject_compat.cpp
    cpp/qtcore/src/qmetatype_compat.cpp
    cpp/qtcore/src/qvariant_compat.cpp
)

target_include_directories(qtrust_qtcore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/cpp/qtcore/include
)

target_link_directories(qtrust_qtcore PRIVATE
    ${RUST_TARGET_DIR}
)

# Link against the qt_core static library (includes QObject)
target_link_libraries(qtrust_qtcore PRIVATE
    -L${RUST_TARGET_DIR} -lqt_core
    -Wl,--start-group
    -lqt_core
    -Wl,--end-group
)

target_compile_features(qtrust_qtcore PUBLIC cxx_std_20)
target_compile_options(qtrust_qtcore PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:Clang>:-Wall -Wextra -Wpedantic>
)

add_dependencies(qtrust_qtcore QtRustLibs)

# ── QByteArray test ──────────────────────────────────────────────────

add_executable(qbytearray_test
    tests/cpp/qbytearray_test.cpp
)

target_link_libraries(qbytearray_test PRIVATE qtrust_qtcore)
target_compile_features(qbytearray_test PRIVATE cxx_std_20)

# ── QObject test ─────────────────────────────────────────────────────

add_executable(qobject_test
    tests/cpp/qobject_test.cpp
)

target_link_libraries(qobject_test PRIVATE qtrust_qtcore)
target_compile_features(qobject_test PRIVATE cxx_std_20)

# ── QMetaType test ───────────────────────────────────────────────────

add_executable(qmetatype_test
    tests/cpp/qmetatype_test.cpp
)

target_link_libraries(qmetatype_test PRIVATE qtrust_qtcore)
target_compile_features(qmetatype_test PRIVATE cxx_std_20)

# ── QVariant test ───────────────────────────────────────────────────

add_executable(qvariant_test
    tests/cpp/qvariant_test.cpp
)

target_link_libraries(qvariant_test PRIVATE qtrust_qtcore)
target_compile_features(qvariant_test PRIVATE cxx_std_20)

# Install targets
include(GNUInstallDirs)

install(TARGETS qtrust_qtcore
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(DIRECTORY cpp/qtcore/include/QtCore
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/QtCore
)

install(DIRECTORY cpp/qtcore/include/qt-ffi
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/qt-ffi
)

# Print build summary message
message(STATUS "")
message(STATUS "QtRust build configuration:")
message(STATUS "  Rust target dir: ${RUST_TARGET_DIR}")
message(STATUS "  Include path: ${CMAKE_CURRENT_SOURCE_DIR}/cpp/qtcore/include")
message(STATUS "  Output lib: ${CMAKE_CURRENT_BINARY_DIR}/lib")
message(STATUS "  Crates built: qt-ffi, qt-core")
message(STATUS "")
