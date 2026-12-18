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
  during the original test-infrastructure pass. The later dynamic-library
  conversion added export annotations to public headers and
  shared-library/package/verification changes; the integrated QObject
  lifecycle work registers objects directly through exported `qobject_*`
  entry points (no internal allocation hook).

## Dynamic shared-library conversion (follow-up)

- Task baseline: `5023987576001f704097912c0d393fab10e40ab7`
  (`test(qt-core): add reproducible CMake/CTest infrastructure`);
  worktree `/tmp/opencode/dynamic-work`, branch
  `integrate/dynamic-lib-architecture`.
- Converted `qtrust_qtcore` from a static library into the single consumer
  shared library `libqtrust_qtcore.so.1.0.0` (SONAME
  `libqtrust_qtcore.so.1`) that privately whole-archive-embeds the Rust
  `libqt_core.a` runtime. Consumers link only `QTRust::Core`; no executable
  links the Rust static archive.
- Added explicit `QTRUST_EXPORT` visibility annotations across the public C++
  and FFI headers and an ELF version script exporting public FFI prefixes and
  public `QMetaType`/`QVariant`/`QObject`/`QObjectData` wrappers while hiding
  internal Rust/C++ symbols.
- Added relocatable RUNPATH handling, path-prefix remapping for Rust
  toolchain/Cargo source strings, CMake 3.16 whole-archive fallback, Debug/
  Release Cargo profiles, install/export package rules (`QTRustCoreConfig.cmake`
  -> `QTRust::Core`), and Clang shared sanitizer runtime staging.
- Added `runtime_state_test`, `dynamic_library_elf_check`,
  `installed_consumer_check`, updated link verification, and required
  documentation:
  - [`DYNAMIC_LIBRARY_ARCHITECTURE.md`](DYNAMIC_LIBRARY_ARCHITECTURE.md)
  - [`DYNAMIC_LIBRARY_BUILDING.md`](DYNAMIC_LIBRARY_BUILDING.md)
  - [`DYNAMIC_LIBRARY_SYMBOLS.md`](DYNAMIC_LIBRARY_SYMBOLS.md)
- Latest validation (Release): 11 CTest tests registered, 11 passed, 0
  failed; Debug, forced fallback, CMake 3.16.8, GNU BFD linker-map, Clang
  ASan/UBSan/TSan (10 tests each, installed consumer omitted), Valgrind
  (including `qobject_test`), installed consumer, and differential Qt 6.12.1
  (12 tests) runs are detailed in `CORE_TEST_EXECUTION_REPORT.md`. The three
  required docs are the detailed architecture/build/symbol evidence.

## Complete static + dynamic distributions and permanent reference (follow-up)

- Worktree `/home/igor/Dev/qt5-worktrees/core-static-dynamic-reference`,
  branch `agent/core-static-dynamic-reference`, base `dev` @ `25ca3413`.
- Added `QTRUST_BUILD_SHARED` / `QTRUST_BUILD_STATIC` (both `ON` by default)
  and explicit exported targets `QTRust::CoreShared` and `QTRust::CoreStatic`.
  `QTRust::Core` remains as a forwarding compatibility target.
- The shared DSO is unchanged architecturally (one DSO, private whole-archive
  Rust runtime, version script, SONAME/RUNPATH); consumers now link
  `QTRust::CoreShared`.
- The static distribution is a **single merged** `libqtrust_qtcore.a`: C++
  compatibility objects are archived and the same Cargo `libqt_core.a` is
  appended with `ar -M ADDLIB` in a POST_BUILD step
  (`cmake/QTRustMergeStatic.cmake`). `QTRust::CoreStatic` propagates
  `QTRUST_QT_CORE_STATIC`, `Threads::Threads` and `${CMAKE_DL_LIBS}`, and the
  package config calls `find_dependency(Threads)`. An `OBJECT_DEPENDS` link
  keeps the merged archive correct on Rust-only incremental rebuilds.
- Added the permanent reference application in
  `rust-qt/examples/core-reference/` with the same sources built as
  `core_reference_shared` and `core_reference_static`; both report
  164 PASS / 0 FAIL / 4 explained SKIP and produce identical output.
- Duplicated the eight C++ component tests as `*_static` variants, added
  `static_link_dependency_check`, `installed_static_consumer_check`, and
  `core_reference_parity_check`. Release and Debug now register 24 CTests
  (all passing); shared-only (12), static-only (11) and differential
  (1 of 24) configurations were also built and tested.
- Documentation added: `CORE_DISTRIBUTION.md`,
  `CORE_REFERENCE_APPLICATION.md`; updated `rust-qt/docs/BUILDING.md`,
  `CORE_TESTING.md`, `DYNAMIC_LIBRARY_BUILDING.md`, this file and
  `CORE_FOUNDATION_TEST_MATRIX.md`.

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
- QObject: `qobject_test` covers lifecycle behavior only (construction/
  destruction counts, parent pointer, parent-destruction cascade,
  child-before-parent, reparenting, multi-level ownership, cycle rejection,
  virtual destructor, mixed lifecycle). The C++ wrapper registers objects in
  the Rust registry from the constructor and destruction cascades through the
  Rust graph, so all eight cases pass. Full QObject support (meta-object,
  signals/slots, properties, events, timers, `deleteLater`, thread affinity,
  `findChild`) is still not implemented or claimed.
- QByteArray `clear()` leaves a non-null empty buffer whereas Qt 6.12.1 makes
  it null; excluded from the otherwise matching 61-line differential probe.
- Full original Qt tests were not rebuilt/run (require full Qt build). System
  Qt 6.12.1 was used only as the optional differential reference executable.
- Sanitizer/Valgrind runs are now present in the execution report. Clang 23
  sanitizers passed; GCC 16 sanitizer runtimes are missing on this host.
  Rust staticlib is not instrumented by the CMake sanitizer flags.
- Named time zones, `QTimeZone` and DST behavior remain unsupported and
  untested.
- Newly observed functional defect (outside this build task):
  `QByteArray::append_slice()` reserves capacity without resizing the Rust
  vector, so `QByteArray b("a"); b.append("bc"); b.append('d');` panics with
  `index out of bounds` in `qbytearray.rs`. The reference application avoids
  this ordering, records it as a documented SKIP, and
  `CORE_DISTRIBUTION.md` gives the reproduction. No functional implementation
  was changed here.
