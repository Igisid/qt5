# Dynamic Library Building, Installation, and Packaging

This document explains how to build the shared `libqtrust_qtcore` library, how
the CMake target is exported as `QTRust::CoreShared` (with `QTRust::Core` kept
as a compatibility alias), how to use an installed package, and which
configurations were validated on Linux. The companion static distribution is
documented in [`CORE_DISTRIBUTION.md`](CORE_DISTRIBUTION.md); architectural
rationale is in [`DYNAMIC_LIBRARY_ARCHITECTURE.md`](DYNAMIC_LIBRARY_ARCHITECTURE.md);
symbol and ELF evidence is in
[`DYNAMIC_LIBRARY_SYMBOLS.md`](DYNAMIC_LIBRARY_SYMBOLS.md).

## Quick start

From the repository/worktree root:

```bash
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release
cmake --build build/rust-qt --parallel
ctest --test-dir build/rust-qt --output-on-failure
```

The build produces:

```text
build/rust-qt/lib/libqtrust_qtcore.so         # development symlink
build/rust-qt/lib/libqtrust_qtcore.so.1       # SONAME symlink
build/rust-qt/lib/libqtrust_qtcore.so.1.0.0   # ELF shared object
build/rust-qt/lib/libqtrust_qtcore.a          # merged static archive (static ON)
```

The Rust static archive (`rust-qt/target/{release,debug}/libqt_core.a`) is a
build-time input only for the DSO. It is merged into `libqtrust_qtcore.a` for
the static distribution; no consumer links the Cargo archive directly.
Use `-DQTRUST_BUILD_SHARED=OFF` or `-DQTRUST_BUILD_STATIC=OFF` to build only
one format.

Installed consumer example:

```bash
cmake --install build/rust-qt --prefix /opt/qtrust
```

```cmake
find_package(QTRustCore CONFIG REQUIRED)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE QTRust::CoreShared)
# For a static consumer use QTRust::CoreStatic instead (never both).
```

`Find`/`CONFIG` resolution expects `CMAKE_PREFIX_PATH` (or the CMake package
path) to include the install prefix; the package install directory is
`${CMAKE_INSTALL_LIBDIR}/cmake/QTRustCore`.

## CMake changes in `rust-qt/CMakeLists.txt`

| Area | Implementation |
|---|---|
| Minimum CMake | Remains `cmake_minimum_required(VERSION 3.16)`; verified with CMake 3.16.8 and CMake 4.2 |
| Project/version | `project(QtRust VERSION 1.0.0 ...)`, library `VERSION 1.0.0`, `SOVERSION 1` |
| Library type | `add_library(qtrust_qtcore SHARED ...)`; aliases `QTRust::CoreShared` and `QTRust::Core`; exported target name `CoreShared` under namespace `QTRust::` |
| Public interface | `PUBLIC` build/install include directories, `PUBLIC cxx_std_20`; target export/install rules |
| Visibility | `CXX_VISIBILITY_PRESET hidden`, `VISIBILITY_INLINES_HIDDEN ON`, `POSITION_INDEPENDENT_CODE ON`; public declarations use `QTRUST_EXPORT`; Linux version script restricts exports |
| Whole archive | CMake >=3.24 uses `$<LINK_LIBRARY:WHOLE_ARCHIVE,${RUST_CORE_LIB}>`; portable fallback uses `-Wl,--whole-archive`/`--no-whole-archive` on ELF, `-Wl,-force_load,` on Apple, `/WHOLEARCHIVE:` on MSVC. `QTRUST_FORCE_WHOLE_ARCHIVE_FALLBACK=ON` forces the fallback for testing |
| Private dependencies | `${RUST_CORE_LIB}`, `Threads::Threads`, `${CMAKE_DL_LIBS}` are all `PRIVATE`; consumers do not inherit the Rust archive path or private system link items |
| Rust profile | Debug CMake build selects Cargo debug profile; Release/unspecified selects release profile; overridable with `QTRUST_CARGO_PROFILE=debug|release` |
| Rust incremental inputs | `CONFIGURE_DEPENDS` file list over workspace Rust sources/manifests/lockfile plus a profile-specific stamp target; changing sources or `RUSTFLAGS` triggers rebuilding the archive |
| Rust flags | `-C relocation-model=pic` plus path remapping of Cargo/Rustup homes to `/cargo`/`/rustup`; caller-supplied `RUSTFLAGS` are preserved |
| Link hardening | Linux `LINKER:--version-script=.../QTRustCore.map`, `--no-undefined`, `-z,defs`, `--as-needed` |
| RUNPATH | `CMAKE_BUILD_RPATH_USE_ORIGIN ON`; library `INSTALL_RPATH "$ORIGIN"` with `INSTALL_RPATH_USE_LINK_PATH OFF`; on Unix `BUILD_WITH_INSTALL_RPATH ON` so build and staged install both have clean `$ORIGIN` (no empty `$ORIGIN:` trailing entry); test executables use `$ORIGIN/lib` |
| Linker map | A configure-time probe detects whether the active linker supports `-Map`; if supported, options generate `${CMAKE_CURRENT_BINARY_DIR}/qtrust_qtcore.map`. Wild/mold configurations without `-Map` still build; GNU BFD generates and is verified |
| Sanitizers | Existing ASan/UBSan/TSan options retained. On Clang/Linux, `-shared-libsan` is added and matching shared runtime DSOs are copied next to the library; install-consumer test is omitted in sanitizer builds because a production package must not propagate sanitizer link flags |
| Tests/CTest | Added `runtime_state_test`, `dynamic_library_elf_check`, `installed_consumer_check` (non-sanitized), `*_static` test variants, `static_link_dependency_check`, `installed_static_consumer_check` and the reference-application checks; `qobject_test` is a regular CTest target now that the QObject lifecycle is integrated |
| Installation | `install(TARGETS qtrust_qtcore [qtrust_qtcore_static] EXPORT QTRustCoreTargets ...)` to `RUNTIME`/`LIBRARY`/`ARCHIVE` destinations; install public headers and `cmake/QTRustCoreConfig*.cmake`, `QTRustCoreTargets.cmake`; config resolves `Threads` for the static target |
| Differential testing | Existing optional `core_value_diff_rust` links `qtrust_qtcore`; reference binary intentionally links `Qt6::Core` |

### Whole-archive behavior on CMake 3.16

CMake 3.16 has neither `$<LINK_LIBRARY:WHOLE_ARCHIVE,...>` (CMake 3.24) nor
the `LINKER:` prefix in `target_link_libraries` (CMake 4.0). The fallback adds
the raw flags directly to the shared target's private link libraries:

```text
-Wl,--whole-archive /path/to/libqt_core.a -Wl,--no-whole-archive
```

With CMake 3.16.8 this produced a working `libqtrust_qtcore.so.1.0.0`; all 11
CTests passed, including `qobject_test`, the ELF checks, and the installed
consumer check. CMake 4.2 with
`-DQTRUST_FORCE_WHOLE_ARCHIVE_FALLBACK=ON` produced the same behavior.

### Rust PIC and reproducible paths

Rust code is compiled with `RUSTFLAGS` containing:

```text
-C relocation-model=pic --remap-path-prefix=<cargo-home>=/cargo --remap-path-prefix=<rustup-home>=/rustup
```

`QTRUST_RUSTFLAGS` is cached so a caller can inspect or override it; external
`RUSTFLAGS` from the environment are prepended before the project flags. The
cache value is build configuration only and is not installed. Release library
strings contain no `/home/...`, `/tmp/...`, worktree, or build paths after
remapping.

### Debug and Release

Both configurations were built and tested:

- Release: Cargo `release` profile, optimized C++ (`-O3 -DNDEBUG`), 11 CTests
  registered, 11 passed, 0 failed.
- Debug: Cargo `debug` profile (`target/debug/libqt_core.a`), Debug C++ flags,
  11 CTests registered, 11 passed, 0 failed.
- Both libraries carry `SONAME libqtrust_qtcore.so.1` and RUNPATH `$ORIGIN`.

## Installed package and independent consumer

`tests/verify_installed_consumer.sh` performs an end-to-end validation:

1. `cmake --install` stages the build into a temporary prefix.
2. It verifies the install contains `libqtrust_qtcore.so.1.0.0`, both SONAME
   symlinks, public headers (including `QTRUST_EXPORT.h`, meta-type registry
   headers, and `qt-ffi/QFfiStatus.h`), and CMake package files.
3. It fails if the prefix contains any `.a` archive or `*_test.cpp` source, or
   if non-library package/header files embed the development source/build
   directories.
4. It configures an independent out-of-source consumer with only
   `-DCMAKE_PREFIX_PATH=<staged-prefix>` (package/system registries disabled)
   using `find_package(QTRustCore CONFIG REQUIRED)` and
   `target_link_libraries(... PRIVATE QTRust::Core)`.
5. It checks the generated compile/link commands use the staged prefix, not the
   development build/source directory, and do not mention `libqt_core.a`.
6. It verifies the installed export propagates
   `INTERFACE_COMPILE_FEATURES "cxx_std_20"` and
   `INTERFACE_INCLUDE_DIRECTORIES "${_IMPORT_PREFIX}/include"`.
7. It verifies both consumer executables have `NEEDED libqtrust_qtcore.so.1`,
   do not link QtCore or a Rust shared library, and resolve the staged installed
   library through ELF RUNPATH without `LD_LIBRARY_PATH`.
8. It runs two distinct executables three times each. Both use two translation
   units, register a custom `InstalledConsumerPayload` type, check shared type
   IDs/lookups/`QVariant` equality/`QString`/`QObject`, and perform 300
   repeated object constructions/destructions. Each run passes with the same
   process-local custom type ID `65536`.

Observed consumer details:

- Installed library: `RUNPATH [$ORIGIN]`, `SONAME [libqtrust_qtcore.so.1]`,
  NEEDED `libstdc++.so.6`, `libgcc_s.so.1`, `libc.so.6`,
  `ld-linux-x86-64.so.2`.
- Consumer build executables: `NEEDED libqtrust_qtcore.so.1` plus the usual
  C++/C runtime libraries; CMake embeds a build-tree RUNPATH pointing at the
  staged prefix library directory so they run directly. This is normal CMake
  build-tree behavior for a consumer linking an installed library; the
  installed library itself is relocatable via `$ORIGIN`.
- Both consumers parse the C++20 compile-time check in `consumer_shared.hpp`,
  confirming the exported `cxx_std_20` feature reaches downstream sources.

Run the check manually from the worktree root:

```bash
./scripts/run-core-tests.sh --cpp-only \
  --component installed_consumer_check --build-dir build/rust-qt
```

Or directly:

```bash
bash rust-qt/tests/verify_installed_consumer.sh \
  --cmake "$(command -v cmake)" \
  --build-dir build/rust-qt \
  --source-dir rust-qt/tests/installed_consumer \
  --dev-source-dir rust-qt
```

## Sanitizer builds

ASan/UBSan/TSan options remain available (`QTRUST_ENABLE_ASAN`,
`QTRUST_ENABLE_UBSAN`, `QTRUST_ENABLE_TSAN`) and are rejected for MSVC or
incompatible combinations. A shared library cannot link Clang's default static
sanitizer runtime with `-z defs`, so on Clang/Linux CMake adds `-shared-libsan`
and copies the matching shared runtime (`libclang_rt.asan.so`,
`libclang_rt.ubsan_standalone.so`, or `libclang_rt.tsan.so`) next to
`libqtrust_qtcore.so`. The library's `$ORIGIN` RUNPATH and tests'
`$ORIGIN/lib` RUNPATH locate them without absolute paths or `LD_LIBRARY_PATH`.

Sanitizer runs register 10 CTests (all pass, 0 failed); the
installed-consumer check is intentionally not registered there because a
normal production package consumer is not linked with sanitizer runtime flags
and the exported target must not propagate them. Rust code is still built by
Cargo without sanitizer instrumentation; these runs validate the C++
wrapper/runtime path only. GCC 16 sanitizer runtimes on this host reference
missing 64-bit runtime files; Clang 23 was used.

## Linker compatibility

- GNU BFD, mold/Wild shared library links were tested. BFD supports `-Map` and
  generates `qtrust_qtcore.map`; the probe disables map generation when the
  active linker rejects `-Map` (as with Wild) rather than forcing a specific
  linker.
- Version-script patterns use mangled C++ symbol globs and C FFI prefixes; GNU
  BFD and Wild both accepted the script and produced 230 exported public
  symbols (plus the version node reported by BFD `nm -D`).
- Test executables link dynamically only; `link_dependency_check` rejects any
  system QtCore dependency, missing `NEEDED libqtrust_qtcore.so.1`, locally
  defined Rust FFI symbols, or non-relocatable build RPATHs.

## Portability notes for Windows and macOS (not built/tested)

The source contains platform branches, but only Linux was compiled and tested.
Do not treat the following as validated support:

- **Windows DLL/import library:** `QTRUST_EXPORT` expands to
  `__declspec(dllexport)`/`__declspec(dllimport)` based on
  `QTRUST_QT_CORE_BUILDING_LIBRARY`. `install(TARGETS ...)` routes the DLL via
  `RUNTIME` and import library via `ARCHIVE`. MSVC fallback uses
  `/WHOLEARCHIVE:${RUST_CORE_LIB}`; CMake 3.24+ should use
  `$<LINK_LIBRARY:WHOLE_ARCHIVE,...>` where supported. Runtime DLL discovery
  and symbol export details need a real Windows validation pass.
- **macOS dylib/@rpath:** library `INSTALL_NAME_DIR "@rpath"`, install RPATH
  `@loader_path`, test RPATH `@loader_path/lib`, and
  `-Wl,-force_load,${RUST_CORE_LIB}` for whole-archive. The ELF version script
  is skipped. A macOS exported-symbol list is not yet implemented, so strict
  hiding of internal Rust symbols on macOS is not guaranteed; a real dylib
  build and `nm` check remain required.

## Related platform/runtime docs

- [`rust-qt/docs/BUILDING.md`](rust-qt/docs/BUILDING.md) — historical
  component notes updated for the current shared library workflow.
- [`CORE_TESTING.md`](CORE_TESTING.md) — full test runner and verification
  commands.
- [`CORE_TEST_EXECUTION_REPORT.md`](CORE_TEST_EXECUTION_REPORT.md) — latest
  executed results, including sanitizer and Valgrind caveats.
