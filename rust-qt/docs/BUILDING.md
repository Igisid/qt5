# Building and Testing Qt Rust Foundation

> **Updated test/build workflow:** authoritative infrastructure, sanitizer,
> Valgrind, differential-testing and link-verification instructions are in
> [`CORE_TESTING.md`](../../CORE_TESTING.md) at the worktree root; latest
> results are in [`CORE_TEST_EXECUTION_REPORT.md`](../../CORE_TEST_EXECUTION_REPORT.md).
> This file is kept for historical build notes.

## Prerequisites

- **Rust toolchain:** nightly-2026-11-26 or later
  ```bash
  rustup install nightly-2026-11-26
  rustup component add rust-src --toolchain nightly-2026-11-26
  ```
- **CMake:** 3.16 or later
- **C++ compiler:** GCC 13+, Clang 16+, or MSVC 2022+
- **Internet:** only for initial `rustup` installation

## Quick Start

From the repository/worktree root:

```bash
cmake -S rust-qt -B build/rust-qt
cmake --build build/rust-qt --parallel
ctest --test-dir build/rust-qt --output-on-failure
```

Or run the unified Cargo + CMake/CTest runner:

```bash
./scripts/run-core-tests.sh
```

## Build Modes

### Release (default)
```bash
cmake .. -DCMAKE_BUILD_TYPE=Release
make
```
Optimized build. Suitable for testing and production.

### Debug
```bash
cmake .. -DCMAKE_BUILD_TYPE=Debug
make
```
Unoptimized build with debug symbols. Useful for debugging.

## Component Breakdown

### 1. Rust Libraries

```bash
# Build Rust workspace (qt-ffi + qt-core)
cd rust-qt
cargo build --release

# Output: target/release/libqt_core.a
#         target/release/libqt_ffi.a
```

### 2. C++ Compatibility Library

```bash
cd rust-qt/build
cmake .. -DCMAKE_BUILD_TYPE=Release
make qtrust_qtcore

# Output: build/lib/libqtrust_qtcore.a
```

### 3. Test Executable

```bash
# Automatically built with `make`
# Output: build/qbytearray_test
```

## Running Tests

Use CTest from the worktree root (see `CORE_TESTING.md` for individual
components, sanitizers, Valgrind and differential testing):

```bash
ctest --test-dir build/rust-qt --output-on-failure
```

The historical `qbytearray_test` executable is at `build/rust-qt/qbytearray_test`
and expects 20 passing checks. Other CMake/CTest targets include
`qstring_test`, `qdatetime_test`, `qvariant_test`, `qmetatype_test`,
`qobject_test`, `core_integration_test` and `link_dependency_check`; see
`CORE_TEST_EXECUTION_REPORT.md` for known skipped limitations.

### C++ Integration Tests

```bash
cd rust-qt/build
./qbytearray_test
```

Expects 20 tests to pass:
- Default construction / null semantics
- Construction from C string / pointer + length
- Copy and move constructors
- Copy and move assignment
- Copy-on-write verification
- Append / append operators (+=)
- Clear / resize
- Equality / inequality
- Embedded null bytes
- STL iterators
- std::string conversion
- Swap
- Capacity / reserve

### Rust Unit Tests

```bash
cd rust-qt
cargo test -p qt-core
```

Tests the Rust `QByteArray` implementation directly, bypassing C++:
- Default is null
- from_cstr / from_cstr_null
- from_ptr_and_len
- const_data null and non-null
- Copy is CoW
- Append / clear
- Resize truncate and grow
- Embedded null bytes
- Equality
- Detach preserves data
- Capacity tracking

## Incremental Builds

CMake detects changes to the Rust source via cargo's fingerprinting. After
modifying Rust code, run `make` again — it will rebuild only the Rust library
if sources changed, then relink C++ if needed.

```bash
# After modifying Rust code:
cd rust-qt/build
make -j$(nproc)

# CMake will:
# 1. Run cargo build (fast if only qt-core changed)
# 2. Copy libqt_core.a to build/lib/
# 3. Recompile C++ files that depend on the header
# 4. Relink executables
```

## Clean Build

```bash
# Full clean
cd rust-qt
rm -rf build/ target/

# Rebuild from scratch
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

## Offline Builds

After the initial `cargo build` downloads all dependencies (none required —
this project has zero external dependencies), all subsequent builds are fully
offline. No network access needed.

```bash
# First build (downloads nothing — all deps are std)
cargo build --release

# Subsequent builds work offline
cargo build --release
```

## Installation (Future)

```bash
cmake --install build --prefix /usr/local
# Installs:
#   /usr/local/lib/libqtrust_qtcore.a
#   /usr/local/include/QtCore/QByteArray.h
```

## Troubleshooting

### "error: no matching package named qt_ffi"
Make sure `Cargo.toml` has `qt-ffi = { path = "../qt-ffi" }`.

### "CMake Error: FindRust.cmake"
This project does NOT use CMake's `find_package(Rust)`. It uses cargo directly.
If you see this error, you may have an old CMakeLists.txt.

### Linker: "Couldn't find library qt_core"
Make sure `build/lib/libqt_core.a` exists. If not, run:
```bash
cd rust-qt/build
make QtRustCoreLib
```

### Rust compilation errors on `#[unsafe(no_mangle)]`
This requires Rust 1.78+. If you get this error, update your toolchain:
```bash
rustup update nightly
```
