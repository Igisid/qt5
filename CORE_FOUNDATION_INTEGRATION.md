# Core Foundation Integration

## Base / provenance

- Integration branch/worktree: landed on `dev` from `integrate/qtcore-foundation` / `/tmp/opencode/qtcore-integration`
- Base commit before integration: `7bb54f8b` (`dev`, includes `afa003ee` QVariant/QString/QDateTime foundation and QMetaType over-aligned test compatibility)
- Reference Qt baseline: `dd510b4e2d2553e13c94fd06cb85ea6bbdea6674`

## Inspected component provenance

| Component | Branch | Commit | Worktree | Status |
|---|---|---|---|---|
| QByteArray | `dev` (foundation) | included in `afa003ee` history/workspace | `/home/igor/Dev/Qt/qt5` | uncommitted foundation files in main workspace before integration commit; present in dev |
| QMetaType | `feature/qmetatype-rust` | `e99e1eb2` | n/a (branch only) | committed |
| QVariant | `feature/qvariant-rust` | `29c08db7` | `/tmp/opencode/qt5-qvariant` | committed; worktree clean except copied untracked foundation files |
| QString | no dedicated branch/worktree found | no dedicated commit SHA found; implementation present as workspace files and committed into `dev` as part of `afa003ee` | `/home/igor/Dev/Qt/qt5` (source of files) | uncommitted-at-origin; provenance recorded from workspace state |
| QDate/QTime/QDateTime | `feat/rust-qdatetime` | source branch from `e99e1eb2` (uncommitted files in worktree) | `/tmp/opencode/qdatetime-wt` | uncommitted work preserved; datetime-specific files integrated into dev/integration |

Notes:
- `6d79809f` on dev merged only QString analysis docs, not QString implementation source.
- `qobject_ffi.rs` had an uncommitted local modification in main workspace (`M rust-qt/crates/qt-core/src/qobject_ffi.rs`); that change was preserved by copying into integration worktree.

## Integration decisions

- Used `dev` (`afa003ee`) as base because it already contained the latest verified QVariant foundation (`29c08db7`) plus QString/QDateTime files.
- Did not merge the whole `feat/rust-qdatetime` rust-qt tree over newer foundation (it was based on `e99e1eb2` and contained stale copies); datetime-specific files were already integrated into dev and were kept.
- Did not overwrite QString implementation; preserved existing files.
- Did not modify original Qt sources.

## Fixes applied during integration

- Fixed QString Rust UTF-16/UTF-8 conversion type errors (`u16/u32/u8` mismatches) in `qstring.rs`.
- Fixed QString append/append_char size-after-resize bug causing out-of-bounds panic.
- Fixed QString debug test data mismatch (test expected "Hello" for 3-char input).
- Added missing QString C ABI constructors/clone exports (`qstr_new`, `qstr_new_from_utf16`, `qstr_new_from_utf8`, `qstr_clone`) to match `QString.h`.
- Fixed `QString.h` integration issues (`qsizetype` used before definition, missing QByteArray include, invalid raw-pointer `offset()` call).
- Fixed `QVariant.h` unqualified hidden-friend `get_if<T>()` lookup in `value()` methods (compile failure in integration test).
- Updated stale `qobject_tests.rs` to match actual `RegistryInner` API (`usize` pointers, no missing `with_registry` helpers).
- Applied `cargo fmt` across workspace.

## Test infrastructure and verification

- Unified CMake/CTest/Cargo workflow, optional sanitizer configurations,
  optional differential probe against an external Qt 6, and link-dependency
  verification are documented in `CORE_TESTING.md`.
- Latest execution details (including explicit skipped checks) are in
  `CORE_TEST_EXECUTION_REPORT.md`; updated matrix is in
  `CORE_FOUNDATION_TEST_MATRIX.md`.
- Production implementation files and public FFI contracts were not modified
  during the test-infrastructure pass.

## Remaining blockers / limitations

- `qmetatype_test`: all 29 checks pass on `dev` after `7bb54f8b` aligned the
  over-aligned registration assertion with Qt 6's `alignOf()` behavior (the
  test no longer expects `alignOf() > 128`; no skip wrapper is used).
- QString C++ wrapper/API is partial:
  - `QString::toUtf8()` on handle-backed strings crashes due to the
    `qstr_to_utf8()` return-type mismatch (`Box<Vec<u8>>` interpreted as
    `QByteArray`); only the default null-handle path is tested.
  - Null and empty are conflated (`QString("")` reports `isNull()`); no
    distinct non-null empty state; `QString() == QString("")` is false in the
    C++ wrapper; appending to a default-constructed `QString` is a no-op.
  - Copy currently deep-clones Rust data; static `fromUtf8`/`fromUtf16` and
    many Qt QString APIs are not exposed by the C++ header.
- QObject: existing `qobject_test` covers only lifecycle assertions. The C++
  wrapper on this branch does not call `qobject_new()`/register in the Rust
  registry, so parent-child destruction cascade and reparenting fail with
  assertions active; reported as CTest SKIP, not fixed. No meta-object,
  signals/slots, events or full QObject support is claimed.
- QByteArray `clear()` leaves a non-null empty buffer whereas Qt 6.12.1 makes
  it null; excluded from the otherwise matching 61-line differential probe.
- Full original Qt tests were not rebuilt/run (require full Qt build). System
  Qt 6.12.1 was used only as the optional differential reference executable.
- Sanitizer/Valgrind runs are now present in the execution report. Clang 23
  sanitizers passed; GCC 16 sanitizer runtimes are missing on this host.
  Rust staticlib is not instrumented by the CMake sanitizer flags.
- Named time zones, `QTimeZone` and DST behavior remain unsupported and
  untested.
