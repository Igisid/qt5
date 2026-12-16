# Core Foundation Test Matrix

## Environment

- OS: Linux (workspace container)
- Rust: `rustc 1.102.0-nightly (6c709eb42 2026-11-25)` / cargo nightly (per `rust-qt/rust-toolchain.toml`)
- C++: `g++` (C++17)

## Rust workspace

| Command | Result |
|---|---|
| `cargo fmt --check` | PASS |
| `cargo check --workspace` | PASS |
| `cargo test --workspace` | PASS (`86 passed; 0 failed; 0 ignored` for `qt-core` lib tests; qt-ffi build tests: 0 tests) |
| `cargo build --release` | PASS |

## C++ tests (built via CMake + manual qdatetime)

| Test | Build | Run | Result |
|---|---|---:|---|
| `qbytearray_test` | PASS | PASS | 20 passed, 0 failed |
| `qmetatype_test` | PASS | FAIL | 28 passed, 1 failed (`test_over_aligned_type_registration`: `mt.alignOf() > 128`) |
| `qvariant_test` | PASS | PASS | 20 passed, 0 failed |
| `qobject_test` | PASS | PASS | All tests passed |
| `qdatetime_test` | PASS (manual g++ link against release staticlib) | PASS | Failures: 0 |
| `qstring_test` | N/A | N/A | no `qstring_test.cpp` present in workspace |

## Combined integration executable

`tests/cpp/core_integration_test.cpp` (manual compile/link against `libqtrust_qtcore.a` + `libqt_core.a`):

- Includes: `QByteArray.h`, `QString.h`, `QMetaType`, `QVariant.h`, `QDate.h`, `QTime.h`, `QDateTime.h`
- Demonstrates: QByteArray data access, QString UTF-16 construction/size, QMetaType Int metadata, QVariant int + QByteArray roundtrip via `value<T>()`, QDate/QTime/QDateTime arithmetic and epoch conversion.
- Result: **PASS** (`Failures: 0`)

## Skipped / not run

- Original Qt tests (require full Qt build).
- Sanitizers/Valgrind.
- Dedicated QString C++ test (not present).
- CMake target for `qdatetime_test` (test exists and passes via manual compile; CMake target not added).

## Notes

- CMake build emitted pre-existing `-Winvalid-constexpr` warnings in QByteArray/QString headers.
- QMetaType over-aligned registration remains a known failing case.
