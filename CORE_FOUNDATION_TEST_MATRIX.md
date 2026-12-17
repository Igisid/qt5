# Core Foundation Test Matrix

Updated: 2026-12-17. See `CORE_TESTING.md` for the reproducible test
infrastructure and `CORE_TEST_EXECUTION_REPORT.md` for full details.

## Environment

- OS: Linux x86_64 (Fedora 46 container)
- Rust: `rustc 1.102.0-nightly (6c709eb42 2026-11-25)` / cargo nightly (per `rust-qt/rust-toolchain.toml`)
- CMake: `4.2.20260121-gfad74f7`
- C++ default: `g++ 16.2.1` (C++20)
- C++ sanitizers: `clang++ 23.1.7` with bundled runtimes
- Reference Qt for optional differential tests: system Qt `6.12.1`

## Rust workspace

| Command | Result |
|---|---|
| `cargo fmt --check` | PASS |
| `cargo check --workspace` | PASS (warnings only) |
| `cargo test --workspace` | PASS (`qt-core`: 86 passed, 0 failed, 0 ignored; `qt-ffi`: 0 tests) |
| `cargo build --release` | PASS |

## C++ tests (CMake + CTest)

Default commands: `cmake -S rust-qt -B build/rust-qt`,
`cmake --build build/rust-qt --parallel`,
`ctest --test-dir build/rust-qt --output-on-failure`.

| Test | Build | CTest status | Result |
|---|---|---|---|
| `qbytearray_test` | PASS | Passed | 20 passed, 0 failed |
| `qstring_test` | PASS | Passed | 153 checks passed, 0 failed, 3 explicit skipped checks (known limitations; see below) |
| `qdatetime_test` | PASS | Passed | all checks pass, `Failures: 0` |
| `qvariant_test` | PASS | Passed | 20 passed, 0 failed |
| `core_integration_test` | PASS | Passed | all checks pass, `Failures: 0` |
| `qobject_test` | PASS (compiles) | **Skipped** (known limitation) | Assertions now active (`#undef NDEBUG`); aborts at `test_parent_destruction` because C++ QObject wrapper does not register with Rust registry |
| `qmetatype_test` | PASS | Passed | 29 passed, 0 failed (including `test_over_aligned_type_registration` after dev commit `7bb54f8b`) |
| `link_dependency_check` | n/a | Passed | No system QtCore linked; Rust FFI symbols present in all test binaries |

CTest totals: 8 registered, 7 passed, 1 skipped, 0 failed. The skipped
`qobject_test` is not reported as passing.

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
It does not cover FFI handle/value APIs, `QMetaObject`/`Q_OBJECT`, signals or
slots, properties, events/timers, `deleteLater`, thread affinity or child
lookup. On this branch the C++ wrapper does not call `qobject_new()` and does
not cascade parent destruction; the binary aborts at the known assertion and
leaks children if run directly. CTest skip wrapper translates only that exact
known assertion; `--strict` treats it as failure.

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

## Optional differential testing

Enabled only with `-DQTRUST_ENABLE_DIFFERENTIAL=ON` and
`-DQTRUST_REFERENCE_QT_DIR=...`; it never builds the original Qt tree.
Compiled two executables from one probe source: Rust (`core_value_diff_rust`)
and reference Qt (`core_value_diff_reference`, linked against system
`Qt6::Core`).

Actual run against Qt 6.12.1: both executables ran and matched on 61
normalized `key=value` lines. Known excluded divergence: after
`QByteArray::clear()`, Qt reports `isNull() == true` while Rust reports
`isNull() == false`. This was a real reference comparison, not a skipped
reference run.

## Sanitizers and Valgrind

- Clang 23 ASan: 7 passed, 1 skipped, 0 failed; no ASan/LSan errors in
  executed tests.
- Clang 23 UBSan: 7 passed, 1 skipped, 0 failed; no UBSan reports.
- Clang 23 TSan: 7 passed, 1 skipped, 0 failed; C++ only, Rust staticlib not
  instrumented.
- GCC 16 sanitizer builds fail to link on this host because
  `/usr/lib64/libasan.so.8.0.0` (and related 64-bit runtime files) are absent.
- Valgrind: `qbytearray_test`, `qstring_test`, `qvariant_test`,
  `qdatetime_test`, `qmetatype_test` and `core_integration_test` show 0
  Valgrind errors and 0 lost bytes (all exit 0). `qobject_test` is
  excluded/skipped due to the known assertion abort.

## Link dependency verification

`link_dependency_check` passed. All normal test link commands reference
`libqtrust_qtcore.a` and the absolute path
`rust-qt/target/release/libqt_core.a`; `ldd` shows no Qt shared libraries on
any normal test executable, and `nm` shows Rust FFI symbols (`qba_*`,
`qstr_*`, `qmt_*`, `qvar_*`, `qdate_*`, `qtime_*`, `qdatetime_*`,
`qobject_*`). The optional reference differential binary intentionally links
`libQt6Core.so.6`; the Rust differential binary does not.

## Skipped / not run

- `qobject_test` known QObject wrapper registration/cascade limitation.
- `qstring_test` three explicit known-limitation skipped checks listed above.
- Full original Qt test suite (not built/run; system Qt 6.12.1 used only for
  the 61-line differential probe).
- Named time zones / DST QDateTime behavior.
- Rust-instrumented sanitizer runs; Windows/macOS/MSVC.
- Valgrind on `qobject_test` (known assertion abort).

## Notes

- CMake build emits pre-existing `-Winvalid-constexpr` warnings in
  `QByteArray.h`/`QString.h` (GCC) and `-Wignored-qualifiers` from
  `QString::operator[]` (Clang).
- The test-infrastructure pass did not modify production implementation
  logic; the dev integration additionally includes the earlier workspace
  unification commit `integrate(qt-core): unify foundation and fix workspace
  build`.
