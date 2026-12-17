# QString API Coverage — Reference vs Implementation

Reference: `qtbase/src/corelib/text/qstring.h` (Qt 6 dev, dd510b4e)

Updated 2026-12-17: rows below reflect the API actually exposed by
`cpp/qtcore/include/QtCore/QString.h` and the current Rust/FFI behavior.
Items that were previously overstated are marked with known limitations; see
`CORE_TESTING.md` and `CORE_TEST_EXECUTION_REPORT.md` for executed tests.

Legend:
- **Implemented** — working for the exposed subset, compiles and passes tests
- **Partially implemented** — present but with documented gaps/defects
- **Not implemented** — not exposed or not working
- **N/A** — not applicable to this phase

## Construction and Ownership

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| Default ctor | `QString() noexcept` | **Implemented** | Null handle, `isNull()`/`isEmpty()` true |
| From UTF-16 | `QString(const unsigned short*, qsizetype=-1)` | **Implemented** | C++ uses `unsigned short`; preserves code units/surrogates |
| From QChar | `QString(unsigned short)` | **Implemented** | Single code unit |
| From UTF-8 | `QString(const char*)` | **Implemented** | Invalid sequences replaced with U+FFFD |
| From QByteArray | `QString(const QByteArray&)` | **Implemented** | UTF-8 via `constData()`; stops at embedded NUL |
| From Latin-1 | `QString(const char*, qsizetype)` | **Not implemented** | Rust has an internal helper; no C++ header overload |
| Copy ctor | `QString(const QString&)` | **Implemented** | Deep clone of Rust `Vec<u16>`; value semantics, not shared CoW storage |
| Move ctor | `QString(QString&&)` | **Implemented** | Transfers handle; source becomes null |
| Destructor | `~QString()` | **Implemented** | Frees Rust state via `qstr_destroy` |
| fromUtf8 static | `static QString fromUtf8(const char*)` | **Not implemented** | Not exposed in C++ header; use `QString(const char*)` |
| fromUtf16 static | `static QString fromUtf16(const char16_t*, qsizetype=-1)` | **Not implemented** | Not exposed in C++ header; no `char16_t` overload |
| fromRawData | `static QString fromRawData(const char16_t*, qsizetype)` | **Not implemented** | Borrows external data |
| fromUtf16 (ushort) | deprecated | **Not implemented** | Kept for compat only |

## Basic Operations

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| size / length | `qsizetype size() const noexcept` | **Implemented** | O(1), UTF-16 code units |
| isEmpty | `bool isEmpty() const noexcept` | **Implemented** | `size() == 0` |
| isNull | `bool isNull() const noexcept` | **Implemented** | Currently also true for constructed empty/cleared strings |
| data / constData | `const unsigned short*` | **Implemented** | NUL-terminated UTF-16 view |
| utf16Data | `const unsigned short* utf16Data() const` | **Implemented** | Alias for `constData()`; no `utf16()` method |
| operator[] | `const unsigned short operator[](qsizetype) const` | **Implemented** | Returns 0 for out-of-bounds |
| clear | `void clear()` | **Implemented** | Resets handle-backed string to empty/null representation |
| append (const&) | `QString& append(const QString&)` | **Implemented** | No-op on default-constructed null C++ handle |
| append (QChar) | `QString& append(unsigned short)` | **Implemented** | Uses temporary single-unit string |
| operator+= | `QString& operator+=(const QString&)` / `(unsigned short)` | **Implemented** | Alias for append |
| equality | `bool operator==(const QString&)` | **Implemented** | Compares UTF-16 content, but wrapper handle check makes `QString() != QString("")` |
| inequality | `bool operator!=(const QString&)` | **Implemented** | Negation of `==` |

## Encoding Conversion

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| toUtf8 | `QByteArray toUtf8() const` | **Partially implemented / broken** | Safe only for default null handle; handle-backed strings crash because `qstr_to_utf8()` returns `Box<Vec<u8>>` reinterpreted as `QByteArray` |
| fromUtf8 | `static QString fromUtf8(const char*)` | **Not implemented** | Not exposed in C++ header |
| fromUtf16 | `static QString fromUtf16(const char16_t*, int=-1)` | **Not implemented** | Not exposed in C++ header |
| UTF-16 data | `const unsigned short* utf16Data() const` | **Implemented** | Null-terminated data |
| fromUtf16_ptr | `QString fromUtf16_ptr(const u16*, int)` | **Not implemented** | Not exposed in C++ header |

## UTF-16 Semantics

| Aspect | Status | Notes |
|--------|--------|-------|
| Size in code units | **Implemented** | Measured in UTF-16 code units |
| Surrogate pairs | **Implemented** | Preserved as 2 code units |
| Unpaired surrogates | **Implemented** | Preserved, not validated/replaced |
| Embedded nulls | **Implemented** | Preserved in explicit-size UTF-16 construction |

## Null vs Empty

| Concept | Status | Notes |
|---------|--------|-------|
| Default-constructed (null) | **Implemented** | `isNull()` true, `isEmpty()` true, null C++ handle |
| Explicitly empty (`QString("")`) | **Implemented, conflated** | `isEmpty()` true and `isNull()` true; non-null handle but Rust representation `[0]` |
| Distinction preserved | **Not preserved** | No distinct non-null empty state is reachable via the current C++ API; `QString() == QString("")` is false because of the wrapper handle check |

## C ABI

| Function | Status | Notes |
|----------|--------|-------|
| `qstr_new()` | **Implemented** | Create null QString |
| `qstr_new_from_utf16()` | **Implemented** | Create from UTF-16 |
| `qstr_new_from_utf8()` | **Implemented** | Create from UTF-8 |
| `qstr_clone()` | **Implemented** | Deep clone (`QString` clone of `Vec<u16>`); not shared CoW |
| `qstr_destroy()` | **Implemented** | Destroy and free |
| `qstr_size()` | **Implemented** | Get size in code units |
| `qstr_is_empty()` | **Implemented** | Check empty |
| `qstr_is_null()` | **Implemented** | Check null |
| `qstr_const_data()` | **Implemented** | Get const data ptr |
| `qstr_utf16_data()` | **Implemented** | Get UTF-16 data ptr |
| `qstr_append()` | **Implemented** | Append another QString |
| `qstr_clear()` | **Implemented** | Clear string |
| `qstr_equal()` | **Implemented** | Compare two QStrings |
| `qstr_to_utf8()` | **Broken** | Returns `Box<Vec<u8>>`; C++ header interprets as `QByteArray*` |
| `qstr_capacity()` | **Implemented** | Get allocated capacity |
| `qstr_reserve()` | **Implemented** | Reserve capacity |
| `qstr_resize()` | **Implemented** | Resize string |
| `qstr_resize_with_char()` | **Implemented** | Resize with fill char |
| `qstr_resize_for_overwrite()` | **Implemented** | Optimized resize |
| `qstr_insert_char()` | **Implemented** | Insert QChar at pos |
| `qstr_remove_range()` | **Implemented** | Remove code unit range |
| `qstr_append_utf16()` | **Implemented** | Append UTF-16 codes |
| `qstr_prepend_char()` | **Implemented** | Prepend QChar |
| `qstr_debug()` | **Implemented** | Debug string output |

## C++ Compatibility Wrapper

| Feature | Status | Notes |
|---------|--------|-------|
| `QString::QString()` | **Implemented** | Default creates null |
| `QString::QString(const unsigned short*, qsizetype)` | **Implemented** | From UTF-16 ptr/size or NUL-terminated |
| `QString::QString(unsigned short)` | **Implemented** | From QChar |
| `QString::QString(const char*)` | **Implemented** | From UTF-8 |
| `QString::QString(const QByteArray&)` | **Implemented** | From QByteArray |
| Copy ctor / assign | **Implemented** | Deep clone/value semantics; not shared storage |
| Move ctor / assign | **Implemented** | Transfers handle and nulls source |
| `~QString()` | **Implemented** | Destroys Rust state |
| `size()` / `length()` | **Implemented** | UTF-16 code units |
| `isEmpty()` / `isNull()` | **Implemented, conflated** | Empty constructed strings report both true |
| `data()` / `constData()` | **Implemented** | UTF-16 data ptr |
| `operator[]` (const) | **Implemented** | Bounds-checked, returns 0 out of range |
| `append(const QString&)` | **Implemented** | No-op on default null handle |
| `clear()` | **Implemented** | Set size 0; resulting state reports null |
| `operator==` / `operator!=` | **Implemented** | Content comparison; wrapper handle check makes `QString() != QString("")` an edge case |
| `toUtf8()` | **Broken for handle-backed strings** | Only default null-handle path safe |
| `operator+=` | **Implemented** | Alias for append |
| `begin()` / `end()` | **Implemented** | Const iterator pointers |

## Known Differences from Qt 6

1. **Storage/ref-count:** Qt uses implicitly shared CoW storage; the current
   Rust `QString` owns a `Vec<u16>` directly and the C++ copy calls
   `qstr_clone()` (deep copy). Observable value semantics hold, but copies are
   not O(1) shared storage.
2. **Memory layout:** Qt stores `QArrayDataPointer<char16_t>` with possible free
   space at begin/end for efficient insert; Rust stores a `Vec<u16>` plus
   trailing NUL.
3. **UTF-8 conversion:** Rust uses explicit replacement character handling; Qt
   uses ICU/Qt converters. Additionally, `toUtf8()` is broken through the
   current FFI return type.
4. **Null vs empty:** Qt distinguishes null from empty; this implementation
   reports `isNull()` for both and cannot construct a non-null empty string.
   The C++ wrapper's handle check also makes `QString() == QString("")` false.
5. **Default-constructed append:** `QString().append(x)` is a no-op because the
   default C++ wrapper has a null handle; construct from `""` or append to a
   non-null string instead.
6. **No QStringView support:** Not implemented in this phase.
7. **No QStringBuilder:** Not implemented.
8. **Limited comparison:** Only `==` and `!=` supported; full comparison suite
   (locale-aware, case folding, ordering) not implemented.
9. **No Unicode validation:** Invalid surrogate sequences preserved internally
   rather than rejected.

## Summary

The earlier percentage summary is superseded by the per-row status above.
Only the subset declared in `QString.h` is tested by `qstring_test.cpp`;
static factories, Latin-1 constructors, `fromRawData`, handle-backed `toUtf8`,
a distinct null/empty state, and shared CoW storage are not implemented (or
not exposed) by this implementation.
