# QDate / QTime / QDateTime — Rust Implementation

## Scope

This deliverable adds a Rust-backed implementation for a meaningful subset of `QDate`, `QTime`, and `QDateTime` (Qt 6 API shape), with a C ABI layer and C++ compatibility headers.

- Reference baseline inspected: Qt sources at revision `dd510b4e2d2553e13c94fd06cb85ea6bbdea6674` (and current checkout as source of truth).
- Actual inspected Qt sources: `qtbase/src/corelib/time/qdatetime.h`, `qtbase/src/corelib/time/qdatetime.cpp`, `qtbase/src/corelib/time/qgregoriancalendar.cpp`, `qtbase/src/corelib/time/qcalendarmath_p.h`.
- Existing Rust foundation inspected: `rust-qt/docs/FOUNDATION_ARCHITECTURE.md`, `rust-qt/docs/FFI_CONTRACT.md`, `rust-qt/crates/qt-core` layout.

## Selected Rust crates

No external Rust crates were added.

Rationale:
- **Calendar/date math**: implemented manually to match Qt Gregorian/proleptic behavior (Julian Day based), avoiding semantic drift from `chrono`/`time`/`jiff` calendar APIs.
- **Time zone / LocalTime**: uses Unix `libc` calls (`localtime_r`, `mktime`) via `extern "C"` on Linux for LocalTime epoch conversion. This is a platform dependency, not a Rust crate dependency.
- **Why not `chrono`/`time`/`jiff` now**: they are good libraries, but Qt compatibility requires exact null/invalid semantics, Qt Julian-day range, and Qt month/year arithmetic clamping; custom logic would still be required. Adding dependencies also conflicts with the workspace constraint and would require dependency availability.

Crate evaluation (summary):
- `time`: good calendar/formatting, limited historical tzdb handling compared to jiff; would not remove need for Qt-specific semantics.
- `chrono`: common, but maintenance/history and tz semantics need care; Qt-specific invalid/overflow rules still custom.
- `chrono-tz`: IANA tz data, useful for named zones, but not needed for current subset.
- `jiff`: strong tz/DST model, good candidate for future full `QTimeZone` support; not used in this subset to keep no new deps.

## Internal representation

### QDate (`rust-qt/crates/qt-core/src/qdate.rs`)
- `struct QDate { jd: i64 }`
- `jd == i64::MIN` = null/invalid (matches Qt null sentinel).
- Valid range: `[-784350574879, 784354017364]` (matches Qt).
- Calendar: proleptic Gregorian (Qt `QGregorianCalendar` math).
- Julian Day conversion uses the same formula structure as Qt (`qgregoriancalendar.cpp` / `qcalendarmath_p.h`), including year 0 handling (no year 0).

### QTime (`rust-qt/crates/qt-core/src/qtime.rs`)
- `struct QTime { mds: i32 }` (milliseconds since start of day), `-1` = null.
- Valid range: `0..=86_399_999`.
- `msecsSinceStartOfDay()` returns `0` for null (matches Qt).
- `addMSecs/addSecs` wrap modulo 24h (Qt behavior).

### QDateTime (`rust-qt/crates/qt-core/src/qdatetime.rs`)
- `struct QDateTime { date: QDate, time: QTime, spec: i32, offset_seconds: i32, cached_offset: i32 }`
- `spec` follows Qt `Qt::TimeSpec` values: `LocalTime=0`, `UTC=1`, `OffsetFromUTC=2`, `TimeZone=3`.
- UTC/OffsetFromUTC epoch conversions are arithmetic (no floating point).
- LocalTime conversions use system local time (`localtime_r`/`mktime`) on Unix/Linux.
- `TimeZone` (named IANA zone / `QTimeZone`) is not supported in this subset.

## C ABI

Exported families:
- `qdate_*` (`rust-qt/crates/qt-core/src/qdate_ffi.rs`)
- `qtime_*` (`rust-qt/crates/qt-core/src/qtime_ffi.rs`)
- `qdatetime_*` (`rust-qt/crates/qt-core/src/qdatetime_ffi.rs`)

Contract:
- Opaque handles (`void*` to Rust boxed values).
- Creation functions return owned handles; destroy functions free them.
- `*_clone` creates an independent copy.
- All FFI functions are panic-safe (`catch_unwind`).
- Null handles are treated defensively (null/0/default return).

## C++ compatibility layer

Headers:
- `rust-qt/cpp/qtcore/include/QtCore/QDate.h`
- `rust-qt/cpp/qtcore/include/QtCore/QTime.h`
- `rust-qt/cpp/qtcore/include/QtCore/QDateTime.h`

Design:
- Thin wrappers forwarding to Rust C ABI.
- No date/time math in C++.
- Value-like C++ classes owning Rust handles (source-compatible subset, not Qt binary ABI compatible).

## Time zone support / boundaries

Supported:
- `Qt::UTC` — full for implemented subset.
- `Qt::OffsetFromUTC` — full for implemented subset (fixed offset seconds).

Partially supported (explicit boundary):
- `Qt::LocalTime` — supported for basic conversions on Unix/Linux via system localtime (`localtime_r`/`mktime`). Behavior depends on system tzdata/rules.
- DST ambiguous/nonexistent local times are not resolved with Qt's `TransitionResolution` API (deferred). Current behavior follows system `mktime/localtime_r` and may differ from Qt in edge transitions.
- No implicit UTC substitution for unsupported named timezone mode.

Not supported:
- `Qt::TimeZone` / named `QTimeZone` IDs.
- `QTimeZone` conversions, transition resolution, tz database abstraction.
- Locale/calendar formatting/parsing (`QString`/`QLocale`-based APIs) in this subset.

## Known differences / risks

- C++ wrappers are handle-owning wrappers (not original Qt memory layout/ABI).
- `QDateTime` LocalTime uses libc system tz calls on Unix; not a full Qt timezone backend.
- DST transition resolution modes (`TransitionResolution`) are not implemented.
- Pre-existing unrelated compile errors exist in other `qt-core` modules in this workspace snapshot (`qstring_ffi`, `qmetatype_ffi` areas); they are outside this task and were not modified.
- The full `qt-core` crate may not build in isolation in this snapshot due to those pre-existing issues; the datetime modules themselves compile and pass tests.

## Build/test notes

Standalone module tests (no external deps):
- `rustc --test` harness for `qdate/qtime/qdatetime` modules: **15 passed, 0 failed**.

C++ smoke test (linked against a small staticlib built from datetime modules only):
- compiled with `g++ -std=c++17` and linked against `libqt_core.a`
- result: **all checks passed, Failures: 0**.
