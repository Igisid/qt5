# Core Foundation Integration

## Base / provenance

- Integration branch/worktree: `integrate/qtcore-foundation` / `/tmp/opencode/qtcore-integration`
- Base commit (integration branch HEAD before this commit): `afa003ee` (`dev`, includes completed QVariant chain)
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

## Remaining blockers / limitations

- `qmetatype_test`: 1 failing test (`test_over_aligned_type_registration`, expects `alignOf() > 128`) — pre-existing/implementation limitation, not fixed.
- QString C++ wrapper/API is still partial and has API-name mismatches vs some Qt idioms (e.g. no `QString::fromUtf8` static; C ABI uses `qstr_new_from_utf8` now added).
- QObject is not implemented as product feature; only existing registry/FFI/tests are integrated.
- Full original Qt tests were not rebuilt/run (would require full Qt build).
- Sanitizer/Valgrind run not executed in this pass.
