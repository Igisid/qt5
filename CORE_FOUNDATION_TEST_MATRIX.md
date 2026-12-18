# Core Foundation Test Matrix

Updated: 2026-12-18. See [`CORE_TESTING.md`](CORE_TESTING.md) for the
reproducible test infrastructure, [`CORE_TEST_EXECUTION_REPORT.md`](CORE_TEST_EXECUTION_REPORT.md)
for full execution details, and the `DYNAMIC_LIBRARY_*.md` documents for the
shared-library architecture, build/install, and ELF/symbol evidence.

## Environment

- OS: Linux x86_64 (Fedora 46 container)
- Rust: `rustc 1.102.0-nightly (6c709eb42 2026-11-25)` / cargo nightly (per `rust-qt/rust-toolchain.toml`)
- CMake: `4.2.20260121-gfad74f7`; fallback validated with CMake 3.16.8
- C++ default: `g++ 16.2.1` (C++20)
- C++ sanitizers: `clang++ 23.1.7` with shared sanitizer runtimes
- Reference Qt for optional differential tests: system Qt `6.12.1`
- Task baseline: `5023987576001f704097912c0d393fab10e40ab7`

## Rust workspace

| Command | Result |
|---|---|
| `cargo fmt --check` | PASS |
| `cargo check --workspace` | PASS (warnings only) |
| `cargo test --workspace` | PASS (`qt-core`: 86 passed, 0 failed, 0 ignored; `qt-ffi`: 0 tests) |
| `cargo build --release` | PASS |

## C++ tests (CMake + CTest)

Default commands: `cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release`,
`cmake --build build/rust-qt --parallel`,
`ctest --test-dir build/rust-qt --output-on-failure`.

The un-suffixed test executables link the shared library `libqtrust_qtcore.so.1`
exported as `QTRust::CoreShared`; the `*_static` variants link the single
merged `libqtrust_qtcore.a` exported as `QTRust::CoreStatic`. Both formats
embed the same Cargo `libqt_core.a`; the Cargo archive is never linked directly
by an executable.

| Test | Build | CTest status | Result |
|---|---|---|---|
| `qbytearray_test` | PASS | Passed | 20 passed, 0 failed |
| `qstring_test` | PASS | Passed | 153 checks passed, 0 failed, 3 explicit skipped checks (known limitations; see below) |
| `qdatetime_test` | PASS | Passed | all checks pass, `Failures: 0` |
| `qvariant_test` | PASS | Passed | 20 passed, 0 failed |
| `core_integration_test` | PASS | Passed | all checks pass, `Failures: 0` |
| `qmetatype_test` | PASS | Passed | 29 passed, 0 failed (including `test_over_aligned_type_registration`) |
| `runtime_state_test` | PASS | Passed | Shared registry/runtime state verified across 2 TUs; ID/count stable over 500 iterations |
| `qobject_test` | PASS | Passed | 8 lifecycle cases pass; assertions active (`#undef NDEBUG`); constructor registers via `qobject_register` and destruction cascades children |
| `link_dependency_check` | n/a | Passed | Every normal executable has `NEEDED libqtrust_qtcore.so.1`, dynamic public references, no local FFI definitions, no QtCore dependency |
| `dynamic_library_elf_check` | n/a | Passed | ELF DYN, SONAME `libqtrust_qtcore.so.1`, RUNPATH `$ORIGIN`, 230 exports, no internal leaks, version node, `ldd -r` clean |
| `qbytearray_test_static` ... `runtime_state_test_static` (8 tests) | PASS | Passed | Same sources and results as the shared variants, linked against the merged static archive |
| `static_link_dependency_check` | n/a | Passed | Merged archive contains Rust runtime; static executables have no shared QtCore/qtrust dependency, no unresolved FFI/Rust symbols |
| `installed_consumer_check` | n/a | Passed (non-sanitized builds) | Staged install consumed via installed package and `QTRust::CoreShared`; two executables run 3x each without `LD_LIBRARY_PATH` |
| `installed_static_consumer_check` | n/a | Passed (non-sanitized builds) | Same consumer sources through `QTRust::CoreStatic`; all FFI symbols local, no shared distribution linked |
| `core_reference_shared_run` / `core_reference_static_run` / `core_reference_parity_check` | PASS | Passed | 164 PASS / 0 FAIL / 4 explained SKIP in each mode; normalized outputs identical |

CTest totals in the standard Release configuration: **24 registered, 24 passed,
0 skipped, 0 failed**.

### Build-configuration matrix

| Configuration | Result |
|---|---|
| Release, GCC 16, CMake 4.2 (both formats) | 24 passed, 0 skipped, 0 failed |
| Debug, GCC 16, CMake 4.2 (both formats) | 24 passed, 0 skipped, 0 failed |
| Shared only (`QTRUST_BUILD_STATIC=OFF`) | 12 passed, 0 skipped, 0 failed |
| Static only (`QTRUST_BUILD_SHARED=OFF`) | 11 passed, 0 skipped, 0 failed |
| Rust-only incremental rebuild | archive re-merged; 24 passed after rebuild |
| Forced whole-archive fallback (`QTRUST_FORCE_WHOLE_ARCHIVE_FALLBACK=ON`) | Historical (pre-dual-format) 11 passed; not re-run in this task |
| CMake 3.16.8 fallback | Historical (pre-dual-format) 11 passed; not re-run in this task |
| GNU BFD + linker map | Historical 11 passed with 2,479 `libqt_core.a(` map entries; this host's active linker does not generate a map |
| Differential against system Qt 6.12.1 | `differential_core_values` passed in this task; separate reference executable, never co-loaded with the Rust DSO |
| Clang 23 ASan / UBSan / TSan | Historical (pre-dual-format) 10 passed each; not re-run in this task |

### `qstring_test` details and skips

Covers only the C++ API exposed by `QString.h`: default/null construction,
`QString("")`, clear, size/length/isEmpty/isNull, data/constData/indexing/
iterators, ASCII/Cyrillic/Chinese/emoji UTF-8 decoding, invalid UTF-8 ->
U+FFFD, explicit and NUL-terminated UTF-16, surrogate pairs, unpaired
surrogates, embedded NULs, copy/move/self-assignment value semantics,
append/`+=`/clear, equality/inequality, QByteArray UTF-8 construction,
QMetaType QString registration (ID 10, name, size, align, flags `0xC003`,
capabilities, construct/copy/destroy/equals), and QVariant QString roundtrip/
copy/move/mutation isolation/equality.

Explicit `SKIP:` checks (counted as skipped, not passing):

1. `toUtf8(handle-backed)` — FFI return-type mismatch returns
   `Box<Vec<u8>>` reinterpreted as `QByteArray`; default null-handle path only
   is safely tested.
2. Cross-constructor null equality — `QString("") != QString()` although both
   report `isNull()`/`isEmpty()`; no reachable non-null empty state.
3. Append to default-constructed `QString` — no-op (null C++ handle);
   `QString("")` and post-`clear()` append work.

Unsupported/not exposed in C++ header: static `fromUtf8`/`fromUtf16`,
`char16_t` overloads, Latin-1 constructors, `fromRawData`, and the C ABI
capacity/resize/insert/remove/prepend surface.

### `qobject_test` scope

Only lifecycle behavior is exercised (construction/destruction counts, parent
pointer, parent-destruction cascade, child-before-parent, reparenting,
multi-level ownership, cycle rejection, virtual destructor, mixed lifecycle).
All eight cases pass. It does not cover FFI handle/value APIs,
`QMetaObject`/`Q_OBJECT`, signals or slots, properties, events/timers,
`deleteLater`, thread affinity or child lookup. The C++ wrapper registers
each object with the Rust registry from the constructor via `qobject_register`
and cascades destruction through the registry; no allocation hook is used.
The executable links dynamically against public `QObject`/`QObjectData` C++
symbols in the DSO.

### `qdatetime_test`

Integrated via CMake/CTest. Covers date arithmetic, leap years, Julian Day
roundtrip, time wraparound, UTC and fixed offsets, pre-epoch timestamps,
invalid dates/times/datetimes and datetime arithmetic. Named time zones,
`QTimeZone`, DST and local-time behavior are unsupported and untested.

### `core_integration_test`

Central cross-component test: QByteArray/QString conversions, QString in
QVariant, QMetaType built-in/lazy registration lookups, QByteArray in QVariant,
custom type registration/roundtrip, QDate/QTime/QDateTime construction,
epoch/UTC/fixed offset/pre-epoch behavior. Non-null `QString::toUtf8()` is not
called due to its known FFI defect. Result: `Failures: 0`.

### `runtime_state_test`

Links two translation units against the shared library and verifies one
process-wide QMetaType registry/Rust runtime: same custom ID across TUs,
duplicate registration reuses entry, name/lookup agreement, cross-TU QVariant
equality/roundtrip, cross-TU QString values/append, 500 repeated object
constructions/destructions, and stable custom registry count afterwards.

### Installed consumer

`installed_consumer_check` stages `cmake --install`, configures a separate
consumer using only the installed `QTRustCore` package (`find_package(... CONFIG
REQUIRED)`, `target_link_libraries(... PRIVATE QTRust::CoreShared)`), verifies
no internal `libqt_core.a`/test sources/development paths are installed,
checks the exported C++20 feature and relocatable include directory, and runs
two multi-TU executables three times each without `LD_LIBRARY_PATH`. Each run
reports custom type ID `65536` and passes all registry/QVariant/QString/QObject
checks.

`installed_static_consumer_check` repeats the same staged install with the
consumer linked to `QTRust::CoreStatic`. It additionally verifies that the
installed merged archive contains the Rust runtime, that the exported static
target defines `QTRUST_QT_CORE_STATIC` and propagates `Threads::Threads`, and
that the executables define all FFI symbols locally with no unresolved QTRust
or Rust symbol and no shared qtrust/QtCore dependency.

## Optional differential testing

Enabled only with `-DQTRUST_ENABLE_DIFFERENTIAL=ON` and
`-DQTRUST_REFERENCE_QT_DIR=...`; it never builds the original Qt tree.
Compiled two executables from one probe source: Rust (`core_value_diff_rust`,
now dynamically linked to `libqtrust_qtcore.so.1`) and reference Qt
(`core_value_diff_reference`, linked against system `Qt6::Core`).

Actual run against Qt 6.12.1: both executables ran and matched on 61 normalized
`key=value` lines. Known excluded divergence: after `QByteArray::clear()`, Qt
reports `isNull() == true` while Rust reports `isNull() == false`. This was a
real reference comparison, not a skipped reference run.

## Sanitizers and Valgrind

- Clang 23 ASan: 10 passed, 0 skipped, 0 failed (installed consumer omitted);
  no ASan/LSan errors in executed tests, including `qobject_test`.
- Clang 23 UBSan: 10 passed, 0 skipped, 0 failed; no UBSan reports.
- Clang 23 TSan: 10 passed, 0 skipped, 0 failed; C++ wrappers/tests only, Rust
  staticlib not instrumented.
- Clang/Linux uses `-shared-libsan`; matching shared runtime DSO is staged next
  to `libqtrust_qtcore.so` and resolved via `$ORIGIN`/`$ORIGIN/lib`.
- GCC 16 sanitizer builds fail to link on this host because
  `/usr/lib64/libasan.so.8.0.0` (and related 64-bit runtime files) are absent.
- Valgrind on all 8 executable tests (`qbytearray`, `qstring`, `qvariant`,
  `qdatetime`, `qmetatype`, `qobject`, `core_integration`, `runtime_state`):
  each reports 0 Valgrind errors, 0 definitely lost, 0 indirectly lost.
  `qobject_test` reports 0 errors/0 definite/0 indirect and 4,060 bytes in 46
  blocks `possibly lost` from process-lifetime Rust globals (other tests
  3,332–4,264 bytes); these are not errors under
  `--errors-for-leak-kinds=definite,indirect`, and no absolute zero-leak claim
  is made.

## Shared-library ELF / symbol verification

- ELF64 `DYN`, SONAME `libqtrust_qtcore.so.1`, symlinks `.so -> .so.1 ->
  .so.1.0.0`, RUNPATH `$ORIGIN`.
- NEEDED: `libstdc++.so.6`, `libgcc_s.so.1`, `libc.so.6`,
  `ld-linux-x86-64.so.2`; no QtCore, no `libqt_core.so`, no TEXTREL.
- 230 exported dynamic symbols: 169 FFI (`qba_*` 17, `qstr_*` 28, `qdate_*` 23,
  `qtime_*` 20, `qdatetime_*` 31, `qvar_*` 17, `qmt_*` 25, `qobject_*` 8) plus
  61 public C++ wrappers (`QMetaType`, `QVariant`, `QObject`, `QObjectData`),
  under version node `QTRUST_QT_CORE_1.0`.
- No internal Rust symbols, legacy `qobject_new`, or `qobject_cpp_new` exported;
  52 runtime undefined imports all resolved; `ldd -r` clean; no development paths in release library
  strings after path remapping (`/rustup`, `/cargo`).
- Test and consumer executables have `NEEDED libqtrust_qtcore.so.1`, no local
  FFI definitions, and no system QtCore dependency (except the intentional
  `core_value_diff_reference`). Detailed evidence is in
  [`DYNAMIC_LIBRARY_SYMBOLS.md`](DYNAMIC_LIBRARY_SYMBOLS.md).

## Skipped / not run

- `qstring_test` three explicit known-limitation skipped checks listed above.
- Full original Qt test suite (not built/run; system Qt 6.12.1 used only for the
  61-line differential probe).
- Named time zones / DST QDateTime behavior.
- `QObject::objectName()` (not implemented) and handle-backed
  `QString::toUtf8()` (FFI defect) are reported as explained SKIPs in the
  reference application.
- Rust-instrumented sanitizer runs; Windows/macOS/MSVC builds.
- Installed consumer check in sanitizer builds (intentionally omitted because a
  production package must not propagate sanitizer link flags).

## Notes

- CMake build emits pre-existing `-Winvalid-constexpr` warnings in
  `QByteArray.h`/`QString.h` (GCC) and `-Wignored-qualifiers` from
  `QString::operator[]` (Clang).
- Runtime library output no longer includes a compatibility static archive;
  `libqtrust_qtcore.so.1.0.0` is the consumer artifact.
