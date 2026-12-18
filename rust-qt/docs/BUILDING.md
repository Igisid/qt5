# Building and Testing Qt Rust Foundation

> **Current workflow:** The consumer artifact is the shared library
> `libqtrust_qtcore.so.1.0.0` (CMake target/package `QTRust::Core`). The Rust
> crate builds a static archive as an internal input, which is embedded
> privately with whole-archive semantics into the shared library. See
> [`CORE_TESTING.md`](../../CORE_TESTING.md) for the complete test workflow,
> [`DYNAMIC_LIBRARY_ARCHITECTURE.md`](../../DYNAMIC_LIBRARY_ARCHITECTURE.md)
> for architecture, [`DYNAMIC_LIBRARY_BUILDING.md`](../../DYNAMIC_LIBRARY_BUILDING.md)
> for build/install/package details, and
> [`DYNAMIC_LIBRARY_SYMBOLS.md`](../../DYNAMIC_LIBRARY_SYMBOLS.md) for
> symbol/ELF verification.

## Prerequisites

- **Rust toolchain:** nightly-2026-11-26 or later
  ```bash
  rustup install nightly-2026-11-26
  rustup component add rust-src --toolchain nightly-2026-11-26
  ```
- **CMake:** 3.16 or later (both 3.16 fallback and CMake 3.24+ whole-archive
  generator-expression paths are supported; tested with 3.16.8 and 4.2).
- **C++ compiler:** GCC 13+, Clang 16+, or MSVC 2022+ (C++20 required;
  Windows/macOS builds are not validated in this environment).
- **Internet:** only for initial `rustup` installation; Cargo workspace has no
  external crate dependencies.

## Quick Start

From the repository/worktree root:

```bash
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release
cmake --build build/rust-qt --parallel
ctest --test-dir build/rust-qt --output-on-failure
```

Or run the unified Cargo + CMake/CTest runner:

```bash
./scripts/run-core-tests.sh
```

## Build Outputs

### 1. Rust workspace (build-time input)

```bash
cd rust-qt
cargo build --release
# Output: target/release/libqt_core.a
#         target/release/libqt_ffi.a
```

`libqt_core.a` contains the Rust runtime and C ABI implementation. It is linked
privately into the shared library with whole-archive semantics so all FFI
objects referenced by inline C++ headers are included.

### 2. Shared library and CMake package

```bash
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release
cmake --build build/rust-qt --parallel

# Outputs:
#   build/rust-qt/lib/libqtrust_qtcore.so
#   build/rust-qt/lib/libqtrust_qtcore.so.1
#   build/rust-qt/lib/libqtrust_qtcore.so.1.0.0
```

`qtrust_qtcore` is an ELF `DYN` shared object on Linux with SONAME
`libqtrust_qtcore.so.1`, relocatable RUNPATH `$ORIGIN`, hidden internal
symbols, and exported public C++ wrappers/FFI under version node
`QTRUST_QT_CORE_1.0`. No static compatibility library is produced or
installed.

### 3. Test executables

All normal tests link dynamically against `libqtrust_qtcore.so.1` with build
RUNPATH `$ORIGIN/lib`. They never link `libqt_core.a` or a system Qt Core.

## Build Modes

### Release (default)
```bash
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release
cmake --build build/rust-qt --parallel
```
Uses Cargo's `release` profile and optimized C++ flags. Suitable for testing
and distribution.

### Debug
```bash
cmake -S rust-qt -B build/rust-qt-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/rust-qt-debug --parallel
```
Uses Cargo's `debug` profile (`target/debug/libqt_core.a`) and unoptimized C++
debug flags. Both Debug and Release builds were validated with 11 CTests
registered (10 passed, `qobject_test` known skip).

## Installation and Downstream Use

```bash
cmake --install build/rust-qt --prefix /opt/qtrust
```

Installed layout (paths follow `GNUInstallDirs`):

```text
/opt/qtrust/include/QtCore/...        # public C++ and FFI headers
/opt/qtrust/include/qt-ffi/...        # FFI status header
/opt/qtrust/lib*/libqtrust_qtcore.so* # versioned DSO + symlinks
/opt/qtrust/lib*/cmake/QTRustCore/    # Config, ConfigVersion, Targets
```

No static archive or test sources are installed. Downstream CMake:

```cmake
find_package(QTRustCore CONFIG REQUIRED)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE QTRust::Core)
```

Set `CMAKE_PREFIX_PATH` (or `QTRustCore_DIR`) to the install prefix. The
imported `QTRust::Core` target propagates the installed include directory and
`cxx_std_20`; it does not propagate the Rust archive or private
thread/dl dependencies.

The `installed_consumer_check` CTest stages an install and validates an
independent out-of-source consumer with two executables, repeated runs,
custom QMetaType registration across translation units, and no
`LD_LIBRARY_PATH`. See `DYNAMIC_LIBRARY_BUILDING.md` for the complete check.

## Running Tests

Use CTest from the build directory:

```bash
ctest --test-dir build/rust-qt --output-on-failure
```

The standard Release CTest run has 11 tests: 10 pass, `qobject_test` is a
known-limitation SKIP (CTest 77), 0 fail. Targets include:

- `qbytearray_test` (20 checks)
- `qstring_test` (153 passed, 0 failed, 3 explicit known-limitation skips)
- `qdatetime_test`
- `qvariant_test` (20 checks)
- `qmetatype_test` (29 checks including over-aligned registration)
- `core_integration_test`
- `runtime_state_test` (shared QMetaType/runtime state across 2 TUs)
- `qobject_test` (known QObject wrapper lifecycle limitation; not a pass)
- `link_dependency_check` (dynamic linkage/ELF dependency verification)
- `dynamic_library_elf_check` (DSO ELF/symbol/version/optional map check)
- `installed_consumer_check` (non-sanitized builds)

Optional differential target `differential_core_values` is added with
`-DQTRUST_ENABLE_DIFFERENTIAL=ON -DQTRUST_REFERENCE_QT_DIR=/usr`; it compares
the Rust shared-library build against system Qt 6.12.1.

See `CORE_TESTING.md` for sanitizer, Valgrind, differential, and individual
component commands.

### C++ Integration Tests

```bash
build/rust-qt/qbytearray_test
```

Expects 20 checks to pass covering default/null construction, C-string and
pointer+length construction, copy/move, copy-on-write/value behavior,
append/`+=`, clear/resize, equality, embedded NULs, STL iterators,
`std::string` conversion, swap, and capacity/reserve.

### Rust Unit Tests

```bash
cd rust-qt
cargo test -p qt-core
```

Tests the Rust `QByteArray`/other core implementations directly, bypassing C++.
At the latest validation `cargo test --workspace` passed 86 `qt-core` tests,
0 failed, 0 ignored (`qt-ffi` has 0 tests).

## Incremental Builds

CMake tracks Rust workspace sources/manifests/lockfile through
`CONFIGURE_DEPENDS` and a profile-specific stamp, and invokes Cargo with
`RUSTFLAGS` containing PIC relocation and toolchain/cargo path remapping.
After modifying Rust code or Rust flags, run the build again:

```bash
cmake --build build/rust-qt --parallel
```

Cargo rebuilds affected Rust objects, then CMake relinks
`libqtrust_qtcore.so.1.0.0` and test executables as needed. Changing Cargo
profile or environment `RUSTFLAGS` also triggers a rebuild; use a fresh build
directory if switching sanitizer/compiler configuration.

## Clean Build

```bash
rm -rf build/rust-qt rust-qt/target
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release
cmake --build build/rust-qt --parallel
```

Do not commit `rust-qt/target/` or build directories.

## Offline Builds

After the initial `cargo build` resolves the local workspace (no external
dependencies are required), builds work offline:

```bash
cargo build --release
```

## CMake Options

- `QTRUST_ENABLE_ASAN`, `QTRUST_ENABLE_UBSAN`, `QTRUST_ENABLE_TSAN` — C++
  sanitizer targets; mutually exclusive rules enforced; Clang/Linux
  automatically uses `-shared-libsan` and stages the shared runtime next to the
  library.
- `QTRUST_ENABLE_DIFFERENTIAL` + `QTRUST_REFERENCE_QT_DIR` — optional reference
  Qt 6 comparison build.
- `QTRUST_FORCE_WHOLE_ARCHIVE_FALLBACK` — force raw whole-archive flags even on
  CMake 3.24+ (used to validate the CMake 3.16 fallback path).
- `QTRUST_CARGO_PROFILE` — `debug` or `release` override for multi-config
  generators.
- `QTRUST_RUSTFLAGS` — cached Rust flags string for the embedded archive.

## Troubleshooting

### "error: no matching package named qt_ffi"
Make sure `rust-qt/Cargo.toml` contains `qt-ffi = { path = "../qt-ffi" }`.

### "CMake Error: FindRust.cmake"
This project does NOT use CMake's `find_package(Rust)`. It invokes Cargo
directly through `QtRustLibs`.

### Linker: "Couldn't find library qt_core" or unresolved `qba_*`/`qmt_*`
The Rust archive must be embedded inside `libqtrust_qtcore.so`, not linked as
a separate shared library. Check that CMake selected the whole-archive branch
and that `RUSTFLAGS` includes PIC (`-C relocation-model=pic`). Inspect the
link line in `CMakeFiles/qtrust_qtcore.dir/link.txt`.

### "undefined reference" from a downstream consumer
Link `QTRust::Core` after `find_package(QTRustCore CONFIG REQUIRED)` and make
sure `CMAKE_PREFIX_PATH` includes the prefix used for `cmake --install`. See
`DYNAMIC_LIBRARY_BUILDING.md`.

### Rust compilation errors on `#[unsafe(no_mangle)]`
This requires Rust 1.78+. If you get this error, update your toolchain:
```bash
rustup update nightly
```

### Known functional limitations
QObject parent-child cascade (`qobject_test` known skip), QString `toUtf8()`
handle-backed path/null-empty semantics/default append, QByteArray `clear()`
nullness, named time zones, and full Qt API coverage remain documented
limitations. They are not fixed by the dynamic-library conversion.
