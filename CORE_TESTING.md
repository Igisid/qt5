# Core Test Infrastructure

This document describes the reproducible Cargo/CMake/CTest workflow for the
Rust Qt Core foundation subset. It covers both distribution formats
(`QTRust::CoreShared` and `QTRust::CoreStatic`), their link/ELF verification,
both installed consumer checks, the permanent reference application in two
modes, sanitizers, Valgrind, and optional differential testing. Detailed
architecture/build/symbol documentation is in:

- [`CORE_DISTRIBUTION.md`](CORE_DISTRIBUTION.md)
- [`CORE_REFERENCE_APPLICATION.md`](CORE_REFERENCE_APPLICATION.md)

- [`DYNAMIC_LIBRARY_ARCHITECTURE.md`](DYNAMIC_LIBRARY_ARCHITECTURE.md)
- [`DYNAMIC_LIBRARY_BUILDING.md`](DYNAMIC_LIBRARY_BUILDING.md)
- [`DYNAMIC_LIBRARY_SYMBOLS.md`](DYNAMIC_LIBRARY_SYMBOLS.md)

Latest executed results and exact skipped items are in
[`CORE_TEST_EXECUTION_REPORT.md`](CORE_TEST_EXECUTION_REPORT.md); the summary
matrix is in [`CORE_FOUNDATION_TEST_MATRIX.md`](CORE_FOUNDATION_TEST_MATRIX.md).

This work changes distribution/link architecture, tests, scripts, and public
export annotations. It does not implement additional Qt classes or change the
documented functional limitations of the foundation subset.

## Prerequisites

- Rust toolchain pinned by `rust-qt/rust-toolchain.toml`
  (`nightly-2026-11-26` in this workspace).
- CMake 3.16 or newer (both CMake 3.16.8 fallback and CMake 4.2 generator
  expression paths are supported and were exercised).
- A C++20 compiler (GCC or Clang). MSVC/Windows and macOS were not built in
  this environment; the sanitizer options and shell verifiers are Unix-only.
- Optional: Valgrind for memory checking.
- Optional: Clang with shared sanitizer runtimes for ASan/UBSan/TSan. On the
  current Fedora 46 container the GCC 16 runtime linker scripts reference
  missing 64-bit runtime files; Clang 23 works.
- Optional: an externally installed Qt 6 development package/CMake prefix for
  differential testing. This project never builds the full original Qt tree.

## Layout and CMake targets

`rust-qt/CMakeLists.txt` builds all Rust crates through a custom Cargo target
(`QtRustLibs`). The single Cargo staticlib
`rust-qt/target/{release,debug}/libqt_core.a` is an implementation input for
**both** distributions:

- `QTRust::CoreShared` (`libqtrust_qtcore.so.1.0.0`) contains the C++
  compatibility wrappers plus the Rust runtime embedded with whole-archive
  semantics.
- `QTRust::CoreStatic` (`libqtrust_qtcore.a`) is a single merged archive: the
  C++ objects are archived and the Rust staticlib is appended with `ar -M
  ADDLIB`. Consumers never see `libqt_core.a`.

`QTRust::Core` is retained as a compatibility forwarding target. Both formats
are enabled by default (`QTRUST_BUILD_SHARED` / `QTRUST_BUILD_STATIC`) and can
be disabled independently; at least one must remain enabled.

| CMake/CTest target | Source | Purpose |
|---|---|---|
| `qbytearray_test` | `tests/cpp/qbytearray_test.cpp` | QByteArray subset (20 checks) |
| `qstring_test` | `tests/cpp/qstring_test.cpp` | QString subset, UTF-8/UTF-16, QMetaType/QVariant integration |
| `qdatetime_test` | `tests/cpp/qdatetime_test.cpp` | QDate/QTime/QDateTime subset |
| `qobject_test` | `tests/cpp/qobject_test.cpp` | QObject lifecycle, parent-child ownership, reparenting (lifecycle-only scope) |
| `qvariant_test` | `tests/cpp/qvariant_test.cpp` | QVariant/QMetaType subset |
| `qmetatype_test` | `tests/cpp/qmetatype_test.cpp` | QMetaType subset (29 checks, including over-aligned registration) |
| `core_integration_test` | `tests/cpp/core_integration_test.cpp` | Cross-component integration scenarios |
| `runtime_state_test` | `tests/cpp/runtime_state_test.cpp` + `runtime_state_peer.cpp` | Shared registry/runtime state across two translation units |
| `link_dependency_check` (CTest only) | `tests/verify_link_dependencies.sh` | Verifies every test executable has `NEEDED libqtrust_qtcore.so.1`, references public symbols dynamically, and has no QtCore/static-runtime dependency |
| `dynamic_library_elf_check` (CTest only) | `tests/verify_dynamic_library.sh` | ELF type/SONAME/RUNPATH, export allow-list, undefined symbols, dependencies, version node, optional linker map |
| `*_static` variants of all eight component tests | same `tests/cpp/*.cpp` sources | Identical functional checks linked against the merged static archive (separate process per test) |
| `static_link_dependency_check` (CTest only) | `tests/verify_static_dependencies.sh` | Verifies the merged archive contains the Rust runtime, static executables have no shared QtCore/qtrust dependency, no FFI symbol is unresolved, and RUNPATHs are relocatable |
| `installed_consumer_check` (CTest only, non-sanitized) | `tests/verify_installed_consumer.sh --variant shared` | Stages an install, builds an independent consumer against `QTRust::CoreShared`, runs two executables repeatedly without `LD_LIBRARY_PATH` |
| `installed_static_consumer_check` (CTest only, non-sanitized) | `tests/verify_installed_consumer.sh --variant static` | Same consumer sources against `QTRust::CoreStatic`; verifies all FFI symbols are defined locally and no shared distribution is linked |
| `core_reference_shared_run` / `core_reference_static_run` / `core_reference_parity_check` | `examples/core-reference/` | Runs the permanent reference application in both modes and diffs normalized output |
| `core_value_diff_rust` / `core_value_diff_reference` (optional) | `tests/differential/core_value_diff.cpp` | Differential probe binaries built only with `QTRUST_ENABLE_DIFFERENTIAL=ON` |
| `differential_core_values` (optional CTest) | `tests/differential/run_differential_test.sh` | Compares normalized output of the Rust and reference-Qt executables |

The un-suffixed test executables link `qtrust_qtcore` dynamically; the
`*_static` variants link `qtrust_qtcore_static` only. No test target receives
the Cargo archive path, and no executable links both distributions. CTest
tests are separate processes.
Keep them separate: `qvariant_test` checks that
`QMetaType(QMetaType::QString)` is an inactive placeholder, while
`qstring_test` and `core_integration_test` register `QString` in the QMetaType
registry. Process isolation prevents cross-test ordering dependence.

## Unified commands

From the repository/worktree root:

```bash
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release
cmake --build build/rust-qt --parallel
ctest --test-dir build/rust-qt --output-on-failure
```

Rust checks from `rust-qt/`:

```bash
cargo fmt --check
cargo check --workspace
cargo test --workspace
cargo build --release
```

### Single runner script

`scripts/run-core-tests.sh` wraps the complete workflow.

```bash
# Full: Cargo fmt/check/test/build + CMake build + CTest
./scripts/run-core-tests.sh

# Rust only
./scripts/run-core-tests.sh --rust-only

# C++ only (CMake build + CTest; CMake invokes Cargo with the selected profile)
./scripts/run-core-tests.sh --cpp-only

# Individual component (short names are normalized to the CTest target)
./scripts/run-core-tests.sh --cpp-only --component qstring
./scripts/run-core-tests.sh --cpp-only --component runtime_state
./scripts/run-core-tests.sh --cpp-only --component dynamic_library_elf_check
./scripts/run-core-tests.sh --cpp-only --component installed_consumer_check
./scripts/run-core-tests.sh --cpp-only --component qdatetime

# Verbose build / CTest output
./scripts/run-core-tests.sh --cpp-only --component qstring --verbose

# Optional sanitizer (use a fresh build directory per sanitizer/compiler)
CXX=clang++ CC=clang ./scripts/run-core-tests.sh --cpp-only \
    --sanitizer asan --build-dir build/rust-qt-asan-clang

# Valgrind memory checks after CTest
./scripts/run-core-tests.sh --cpp-only --valgrind

# Optional differential run against system Qt 6 (package prefix or Qt CMake dir)
./scripts/run-core-tests.sh --cpp-only --differential /usr \
    --build-dir build/rust-qt-differential
```

Other options: `--build-dir DIR` (relative paths are relative to the worktree
root), `--full` (default mode), and `JOBS=N` in the environment. `--rust-only`
cannot be combined with C++-only options. The default build directory is
`build/rust-qt`, with `-asan`/`-ubsan`/`-tsan` and/or `-differential` suffixes
when those options are used.

## Test coverage and intentional skips

### `qstring_test`

`tests/cpp/qstring_test.cpp` covers only the API actually exposed by
`cpp/qtcore/include/QtCore/QString.h`:

- default/null construction, `QString("")`, `clear()`, empty/null flags,
  `size()`, `length()`, `data()`, `constData()`, `utf16Data()` path via
  `constData()`, indexing, iterators;
- UTF-8 construction for ASCII, Cyrillic, Chinese and emoji, invalid UTF-8
  replacement with U+FFFD;
- explicit and NUL-terminated UTF-16 construction, surrogate pairs, unpaired
  surrogates, embedded NULs, trailing NUL handling;
- copy/move construction and assignment (including self-assignment), value
  independence after mutation (the current implementation deep-clones rather
  than sharing storage, so this verifies value semantics, not O(1) CoW);
- `append(QString)`, `append(unsigned short)`, `operator+=`, `clear()`;
- equality/inequality with ASCII, non-ASCII and embedded-NUL strings;
- `QByteArray` construction interoperability (UTF-8 including invalid bytes and
  embedded-NUL truncation through the C-string constructor);
- `QMetaType` lazy registration of `QString` (built-in ID 10, name, size,
  alignment, flags `0xC003`, capability queries, construct/copy/destroy/equals)
  and `QVariant` `fromValue`/`get_if`/`value`/`setValue`/copy/move/equality and
  repeated construct/destroy loop.

Known limitations are reported explicitly as `SKIP:` lines and counted in the
summary; they are never counted as passed checks:

1. **`toUtf8()` on handle-backed strings is broken.** The Rust
   `qstr_to_utf8()` allocates `Box<Vec<u8>>` while `QString.h` reinterprets the
   returned pointer as `const QByteArray*` and copies it. Only the
   default-constructed `QString` path with a null handle is exercised safely
   (returns an empty/null `QByteArray`); a handle-backed string is skipped to
   avoid crashing the test binary.
2. **Null vs empty is conflated.** `QString("")` and
   `QString("x"); s.clear()` report `isNull() == true` and `isEmpty() == true`.
   The C++ API cannot currently produce a distinct non-null empty string.
   Because the C++ `operator==` checks handle presence before calling Rust,
   `QString() == QString("")` is `false` even though both report `isNull()`.
   Same-kind empty instances (`QString("") == QString("")` and
   `QString() == QString()`) compare equal.
3. **`append()` on a default-constructed `QString` is a no-op.** Default
   construction stores a null handle; `QString::append()` in the C++ wrapper
   only forwards to Rust when both handles are non-null. `QString("")` has a
   non-null Rust handle, so appending to it works, as does appending after
   `clear()` on a constructed non-empty string.

Not exposed in the C++ header and therefore not tested: static
`QString::fromUtf8`/`fromUtf16`, `char16_t` overloads, Latin-1 constructors,
`fromRawData`, and the C ABI capacity/resize/insert/remove/prepend surface.
UTF-8 conversion of handle-backed strings and a non-null empty representation
remain unsupported by the current implementation.

### `qdatetime_test` and `core_integration_test`

`qdatetime_test` is integrated as a normal CMake/CTest target and covers date
arithmetic, leap years, Julian Day conversion, time wraparound, UTC and fixed
offsets, pre-epoch timestamps, invalid states, and date/time/datetime
arithmetic. Named time zones, `QTimeZone`, daylight-saving transitions and
system local-time behavior are out of scope and are not tested.

`core_integration_test` is the central cross-component test. It exercises
`QString`/`QByteArray` conversions, `QByteArray` in `QVariant`, built-in
`QMetaType` metadata (`int`, `QString`), lazy custom-type registration and
`QVariant` roundtrip, `QDate`/`QTime`/`QDateTime` construction, epoch, fixed
offset and pre-epoch behavior. The non-null `QString::toUtf8()` path is
intentionally not called for the same FFI defect documented above.

### `runtime_state_test`

`runtime_state_test` links two translation units against the shared library and
verifies the process-wide Rust runtime state:

- both TUs obtain the same custom type ID from `qRegisterMetaType`;
- duplicate registration increments the shared registry exactly once;
- `qMetaTypeId`, `QMetaType::fromType`, and `qmt_from_name` agree;
- `QVariant` equality and value roundtrip work across TUs;
- `QString` values and append work across TUs;
- 500 iterations of `QVariant`/`QString` creation and destruction leave the
  custom registry count stable.

This validates the single-DSO architecture: all translation units resolve the
same FFI symbols from `libqtrust_qtcore.so.1`, so there is one QMetaType
registry and one Rust allocator per process. Separate executables start with a
fresh registry (the installed consumer observes custom type ID `65536` in each
process).

### `qobject_test` scope and status

`tests/cpp/qobject_test.cpp` contains eight lifecycle-oriented test functions:

- basic construction/destruction counts and `parent()`;
- parent destruction deleting children;
- child destruction before parent;
- reparenting via `setParent()`;
- multi-level parent-child ownership;
- cyclic relationship rejection;
- virtual destructor dispatch;
- mixed independent delete and parent cascade.

It does **not** test FFI handles directly, `QMetaObject`/`Q_OBJECT`, signals or
slots, properties, events/timers, `deleteLater`, thread affinity, or
`findChild`/`findChildren`. Passing it must not be interpreted as full QObject
support.

Two integration facts matter:

- The test uses `<cassert>`. `CMakeLists.txt` builds in Release by default,
  which defines `NDEBUG` and would compile all checks out. The test source has
  `#undef NDEBUG` before `<cassert>` so its assertions are always active.
- `cpp/qtcore/src/qobject_compat.cpp` allocates `QObjectData` and registers
  each object with the Rust registry from the constructor via
  `qobject_register()`. Destruction queries `qobject_begin_destroy()`, deletes
  children returned by `qobject_take_next_child()`, and unregisters with
  `qobject_unregister_child()`; `setParent()` uses `qobject_set_parent()`.
  Parent destruction therefore cascades to all children, reparenting updates
  both sides, and cyclic parenting is rejected. `qobject_test` is a regular
  CTest target and passes all eight lifecycle cases in Release, Debug,
  sanitizer, and Valgrind runs.

The test executable links dynamically to the public `QObject`/`QObjectData`
C++ symbols in `libqtrust_qtcore.so.1`; `link_dependency_check` accepts those
public C++ dynamic references as well as FFI references. The eight
`qobject_*` FFI entries used by the wrapper are exported from the DSO under
`QTRUST_QT_CORE_1.0`; no internal allocation hook is used or exported.

### `qmetatype_test`

`tests/cpp/qmetatype_test.cpp` runs 29 checks. On the current baseline all 29
checks pass, including `test_over_aligned_type_registration` (aligned with
Qt 6's `alignOf()` behavior by the earlier `7bb54f8b` baseline commit). The
test is registered directly as a normal CTest target with no skip wrapper.

## Link-dependency verification

CTest includes `link_dependency_check`, which runs
`tests/verify_link_dependencies.sh` over the shared library and all normal test
executables (not the optional reference-Qt binary). It fails if:

- an executable lacks `NEEDED libqtrust_qtcore.so.1`;
- `ldd`/`readelf` reports a system `libQt<...>Core` or a `libqt_core.so`
  dependency;
- `ldd` reports `not found` or an unresolved dependency;
- the executable has no dynamic undefined references to public FFI or C++
  symbols from the library;
- the executable contains local definitions of Rust FFI symbols (statically
  embedded runtime);
- an executable has a non-`$ORIGIN` RPATH/RUNPATH.

Reproduce manually from the worktree root:

```bash
# Inspect the generated link line: should link qtrust_qtcore only, never
# libqt_core.a or -lQt*Core.
cat build/rust-qt/CMakeFiles/qstring_test.dir/link.txt

# Runtime dependencies: libqtrust_qtcore.so.1, libstdc++, libm, libgcc_s,
# libc and the loader; no Qt libraries.
ldd build/rust-qt/qstring_test
readelf -d build/rust-qt/qstring_test | grep -E 'NEEDED|RUNPATH|RPATH'

# Dynamic references to public library symbols (not local FFI definitions).
nm -D --undefined-only build/rust-qt/qstring_test \
    | grep -E 'qstr_|qmt_|qvar_|QMetaType|QVariant'

# The archive still defines the FFI entry points, but it is embedded only in
# the shared library, not linked into the executable.
nm -g --defined-only rust-qt/target/release/libqt_core.a \
    | grep -E ' T (qstr_new_from_utf8|qba_new|qmt_init_registry|qvar_new|qdate_new|qtime_new|qdatetime_new|qobject_register)$'
```

Expected test executable dependencies are `libqtrust_qtcore.so.1`,
`libstdc++.so.6`, `libm.so.6`, `libgcc_s.so.1`, `libc.so.6`, and the loader.
The optional `core_value_diff_reference` binary intentionally links the
external `Qt6::Core` target; `core_value_diff_rust` links
`libqtrust_qtcore.so.1` and must not link QtCore.

### Static distribution checks

`static_link_dependency_check` runs `tests/verify_static_dependencies.sh` over
`libqtrust_qtcore.a` and all eight `*_static` executables. It verifies the
merged archive is a real `ar` archive containing the Rust runtime symbols, the
executables define the FFI symbols locally, no `libqtrust_qtcore.so`, system
QtCore or `libqt_core.so` is needed, no QTRust/Rust internal symbol remains
undefined, and RUNPATHs stay relocatable.

```bash
nm -g --defined-only build/rust-qt/lib/libqtrust_qtcore.a \
    | grep -E 'qmt_init_registry|qba_new|qobject_register'
ctest --test-dir build/rust-qt -R 'static' --output-on-failure
```

`installed_static_consumer_check` repeats the installed-consumer test with
`--variant static`; the consumer links `QTRust::CoreStatic` and must resolve
all Rust/native dependencies from the staged package alone.

### Reference application in both modes

`core_reference_shared_run`, `core_reference_static_run` and
`core_reference_parity_check` execute the same `examples/core-reference`
sources against each target and diff normalized output. Current result in both
Debug and Release: 164 PASS, 0 FAIL, 4 explained SKIP per mode, identical
output. See `CORE_REFERENCE_APPLICATION.md`.

## Shared-library ELF verification

`dynamic_library_elf_check` runs `tests/verify_dynamic_library.sh` against the
built DSO and optional linker map. It checks ELF type `DYN`, SONAME
`libqtrust_qtcore.so.1`, relocatable RUNPATH, exported FFI/C++ allow-list,
absence of Rust/internal exports, undefined-symbol/`ldd -r` cleanliness, no
QtCore/`libqt_core.so` dependency, version node `QTRUST_QT_CORE_1.0`, and
whole-archive evidence in a GNU BFD map when present.

```bash
bash rust-qt/tests/verify_dynamic_library.sh \
  build/rust-qt/lib/libqtrust_qtcore.so.1.0.0 \
  build/rust-qt/qtrust_qtcore.map   # omit map if the active linker lacks -Map
```

See [`DYNAMIC_LIBRARY_SYMBOLS.md`](DYNAMIC_LIBRARY_SYMBOLS.md) for the complete
export inventory, linker-map counts, undefined-symbol table, and ELF output.
The latest Linux Release library has 230 exported dynamic symbols (169 FFI +
61 public C++), no internal Rust leaks, 52 standard-runtime undefined imports
resolved by NEEDED libraries, `RUNPATH [$ORIGIN]`, and no development paths in
its strings.

## Installed consumer verification

`installed_consumer_check` is registered in non-sanitized builds. It:

1. stages `cmake --install` into a temporary prefix;
2. verifies the installed library/SONAME symlinks, public headers, and CMake
   package files;
3. rejects static archives, test sources, or embedded development paths in the
   installed tree;
4. configures an independent out-of-source consumer with only
   `CMAKE_PREFIX_PATH=<prefix>` and `find_package(QTRustCore CONFIG REQUIRED)`;
5. verifies the imported target propagates C++20 and the relocatable include
   directory, and that compile/link commands use only the staged prefix;
6. runs two different consumer executables three times each without
   `LD_LIBRARY_PATH`.

The consumer uses multiple translation units, a custom registered type,
`QVariant` equality/roundtrip, `QString` operations, `QByteArray`,
`QDate`/`QTime`/`QDateTime`, and `QObject` parent/child construction. Each run
reports `consumer_one`/`consumer_two: installed consumer checks passed` with
process-local custom type ID `65536`; the registry remains stable across 300
repeated object constructions. Run it directly with:

```bash
bash rust-qt/tests/verify_installed_consumer.sh \
  --cmake "$(command -v cmake)" \
  --build-dir build/rust-qt \
  --source-dir rust-qt/tests/installed_consumer \
  --dev-source-dir rust-qt
```

## Sanitizers

CMake options (off by default, applied to C++ targets; the Rust static library
is built by Cargo without sanitizer instrumentation unless rebuilt separately
with matching `RUSTFLAGS`):

```bash
cmake -S rust-qt -B build/rust-qt-asan \
    -DQTRUST_ENABLE_ASAN=ON
cmake -S rust-qt -B build/rust-qt-ubsan \
    -DQTRUST_ENABLE_UBSAN=ON
cmake -S rust-qt -B build/rust-qt-tsan \
    -DQTRUST_ENABLE_TSAN=ON
```

Flags are `-fsanitize=address -fno-omit-frame-pointer` for ASan,
`-fsanitize=undefined -fno-sanitize-recover=all -fno-omit-frame-pointer` for
UBSan, and `-fsanitize=thread -fno-omit-frame-pointer` for TSan, with the
corresponding link flags. They are supported with GCC/Clang only (MSVC
sanitizer configuration is rejected by this CMake file).

Compatibility and caveats:

- ASan + TSan are mutually exclusive and CMake rejects that combination.
- TSan + UBSan is rejected by CMake in this setup.
- Do not combine a sanitizer build with `--valgrind` or Valgrind/Helgrind;
  sanitizer runtimes and Valgrind do not compose.
- TSan is only meaningful when the code under test is instrumented. The Rust
  static library is not instrumented by these CMake options, so the TSan CTest
  run validates the C++ wrapper/runtime path, not races inside Rust. Run Cargo
  tests with matching Rust sanitizer tooling separately for Rust coverage.
- Clang on Linux defaults to the static sanitizer runtime, which cannot be
  linked into the shared library with `-z defs`. CMake adds `-shared-libsan` and
  stages the matching shared runtime next to the library
  (`libclang_rt.asan.so`, `libclang_rt.ubsan_standalone.so`, or
  `libclang_rt.tsan.so`). Library `$ORIGIN` and test `$ORIGIN/lib` RUNPATHs
  locate them without absolute paths or `LD_LIBRARY_PATH`.
- The installed-consumer CTest is omitted in sanitizer builds because a normal
  production consumer is not linked with sanitizer flags and the exported
  package must not propagate them. Sanitizer runs therefore register 10 tests:
  all 10 pass, 0 failed.
- On this container, GCC 16 sanitizer links fail because
  `/usr/lib/gcc/x86_64-redhat-linux/16/libasan.so` (and the corresponding
  UBSan/TSan linker scripts) reference missing 64-bit runtime files such as
  `/usr/lib64/libasan.so.8.0.0`. Use Clang 23 with a fresh build directory:

```bash
CXX=clang++ CC=clang ./scripts/run-core-tests.sh --cpp-only \
    --sanitizer asan --build-dir build/rust-qt-asan-clang
CXX=clang++ CC=clang ./scripts/run-core-tests.sh --cpp-only \
    --sanitizer ubsan --build-dir build/rust-qt-ubsan-clang
CXX=clang++ CC=clang ./scripts/run-core-tests.sh --cpp-only \
    --sanitizer tsan --build-dir build/rust-qt-tsan-clang
```

`qobject_test` now participates in all sanitizer runs; the Rust staticlib
itself remains uninstrumented by these CMake flags.

## Valgrind

Valgrind is optional. Run the normal (non-sanitized) build:

```bash
# Equivalent raw invocation used by the script for one executable:
DEBUGINFOD_URLS="" valgrind \
    --error-exitcode=99 \
    --leak-check=full \
    --errors-for-leak-kinds=definite,indirect \
    --track-origins=yes \
    build/rust-qt/qstring_test

# All default Valgrind targets:
./scripts/run-core-tests.sh --cpp-only --valgrind

# One target:
./scripts/run-core-tests.sh --cpp-only --valgrind --component qstring
```

The default Valgrind set is `qbytearray_test`, `qstring_test`,
`qvariant_test`, `qdatetime_test`, `qmetatype_test`, `qobject_test`,
`core_integration_test`, and `runtime_state_test`. The script fails on
Valgrind-detected errors (`--error-exitcode=99`) or a nonzero test status.
Valgrind reports are only meaningful for the non-sanitized build; do not mix
with ASan/TSan.

All eight default targets report `ERROR SUMMARY: 0 errors`,
`definitely lost: 0`, and `indirectly lost: 0`. Valgrind also reports
`possibly lost` allocations from process-lifetime Rust registry/global
initialization; these are not errors under the configured leak categories and
must not be described as an absolute zero-leak result. See the execution
report for per-binary counts.

## Differential testing against a reference Qt

Differential testing is optional and disabled by default. It requires an
externally installed Qt 6 (development headers and CMake config); this project
never builds the original Qt tree automatically.

```bash
cmake -S rust-qt -B build/rust-qt-differential \
    -DQTRUST_ENABLE_DIFFERENTIAL=ON \
    -DQTRUST_REFERENCE_QT_DIR=/usr
cmake --build build/rust-qt-differential --parallel
ctest --test-dir build/rust-qt-differential -R differential_core_values \
    --output-on-failure

# Or via the unified script:
./scripts/run-core-tests.sh --cpp-only --differential /usr \
    --build-dir build/rust-qt-differential
```

`QTRUST_REFERENCE_QT_DIR` is prepended to `CMAKE_PREFIX_PATH` and may be a Qt
installation prefix or a Qt CMake package directory. The same source
(`tests/differential/core_value_diff.cpp`) is compiled twice:
`core_value_diff_rust` links `qtrust_qtcore`, while `core_value_diff_reference`
is compiled with `QTRUST_DIFF_REFERENCE_QT=1` and links `Qt6::Core`. Both
programs emit normalized `key=value` lines; `run_differential_test.sh` sets
`LC_ALL=C`, runs both executables, reports executable failures separately, and
compares the outputs with `diff -u`.

Compatibility is only claimed for the cases actually executed by the reference
binary. If the reference executable was not built or not run, do not report a
differential result. In the latest execution, the reference Qt 6.12.1 binary
ran and matched the Rust output for 61 normalized lines; one known divergence
is intentionally not emitted by the probe: `QByteArray::clear()` makes the
array null in Qt (`isNull() == true`), while the Rust implementation keeps a
non-null empty buffer (`isNull() == false`). The probe still checks `size()`
and `isEmpty()` after `clear()`. Build warnings from Qt 6.12.1's deprecated
`Qt::TimeSpec` overloads are expected and do not affect the result.

## Remaining limitations

- QObject coverage is lifecycle-only: no `QMetaObject`/`Q_OBJECT`, signals or
  slots, properties, events/timers, `deleteLater`, thread affinity, or
  `findChild`/`findChildren`.
- `qstring_test` has three explicit skipped checks: handle-backed `toUtf8()`,
  null/empty equality, and append to a default-constructed string.
- `QByteArray::clear()` nullness differs from Qt 6.12.1.
- Named time zones, `QTimeZone`, DST/local-time behavior, full Qt API surface,
  original Qt test suite, Rust-instrumented sanitizers, and Windows/macOS/MSVC
  validation remain out of scope.
- Valgrind reports process-lifetime Rust globals as `possibly lost`; no
  absolute zero-leak claim is made.
