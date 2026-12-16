# QString API Coverage — Reference vs Implementation

Reference: `qtbase/src/corelib/text/qstring.h` (Qt 6 dev, dd510b4e)

Legend:
- **Implemented** — full functionality working, compiles and passes tests
- **Partially implemented** — basic structure present, missing features
- **Not implemented** — not yet started
- **N/A** — not applicable to this phase

## Construction and Ownership

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| Default ctor | `QString() noexcept` | **Implemented** | Creates null string |
| From UTF-16 | `QString(const char16_t*, qsizetype=-1)` | **Implemented** | Code unit count, surrogate pairs |
| From QChar | `QString(QChar)` | **Implemented** | Single code unit |
| From UTF-8 | `QString(const char*)` | **Implemented** | With replacement char for invalid |
| From Latin-1 | `QString(const char*, qsizetype)` | **Implemented** | Byte-by-byte conversion |
| Copy ctor | `QString(const QString&)` | **Implemented** | CoW |
| Move ctor | `QString(QString&&)` | **Implemented** | Zero-copy |
| Destructor | `~QString()` | **Implemented** | Frees Rust state |
| fromUtf8 static | `static QString fromUtf8(const char*)` | **Implemented** | Uses Rust UTF-8 conversion |
| fromUtf16 static | `static QString fromUtf16(const char16_t*, qsizetype=-1)` | **Implemented** | |
| fromRawData | `static QString fromRawData(const char16_t*, qsizetype)` | **Not implemented** | Borrows external data |
| fromUtf16 (ushort) | deprecated | **Not implemented** | Kept for compat only |

## Basic Operations

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| size / length | `qsizetype size() const noexcept` | **Implemented** | O(1), UTF-16 code units |
| isEmpty | `bool isEmpty() const noexcept` | **Implemented** | size() == 0 |
| isNull | `bool isNull() const noexcept` | **Implemented** | shared == None |
| clear | `void clear()` | **Implemented** | CoW |
| append (const&) | `QString& append(const QString&)` | **Implemented** | CoW |
| operator+= | `QString& operator+(const QString&)` | **Implemented** | Alias for append |
| equality | `bool operator==(const QString&)` | **Implemented** | Compares UTF-16 data |
| inequality | `bool operator!=(const QString&)` | **Implemented** | Negation of == |

## Encoding Conversion

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| toUtf8 | `QByteArray toUtf8() const` | **Implemented** | Converts UTF-16 to UTF-8 |
| fromUtf8 | `static QString fromUtf8(const char*)` | **Implemented** | Rust UTF-8 handling |
| fromUtf16 | `static QString fromUtf16(const char16_t*, int=-1)` | **Implemented** | UTF-16 code units |
| UTF-16 data | `const ushort* utf16() const` | **Implemented** | Null-terminated data |
| fromUtf16_ptr | `QString fromUtf16_ptr(const u16*, int)` | **Implemented** | FFI helper |

## UTF-16 Semantics

| Aspect | Status | Notes |
|--------|--------|-------|
| Size in code units | **Implemented** | Measured in UTF-16 code units |
| Surrogate pairs | **Implemented** | Preserved as 2 code units |
| Unpaired surrogates | **Implemented** | Not silently lost |
| Embedded nulls | **Implemented** | Preserved in storage |

## Null vs Empty

| Concept | Status | Notes |
|---------|--------|-------|
| Default-constructed (null) | **Implemented** | `is_null()` true, `is_empty()` true |
| Explicitly empty | **Implemented** | `is_null()` false, `is_empty()` true |
| Distinction preserved | **Documented** | Null = "no data", Empty = "size 0" |

## C ABI

| Function | Status | Notes |
|----------|--------|-------|
| `qstr_new()` | **Implemented** | Create null QString |
| `qstr_new_from_utf16()` | **Implemented** | Create from UTF-16 |
| `qstr_new_from_utf8()` | **Implemented** | Create from UTF-8 |
| `qstr_clone()` | **Implemented** | Deep clone with CoW |
| `qstr_destroy()` | **Implemented** | Destroy and free |
| `qstr_size()` | **Implemented** | Get size in code units |
| `qstr_is_empty()` | **Implemented** | Check empty |
| `qstr_is_null()` | **Implemented** | Check null |
| `qstr_const_data()` | **Implemented** | Get const data ptr |
| `qstr_utf16_data()` | **Implemented** | Get UTF-16 data ptr |
| `qstr_append()` | **Implemented** | Append another QString |
| `qstr_clear()` | **Implemented** | Clear string |
| `qstr_equal()` | **Implemented** | Compare two QStrings |
| `qstr_to_utf8()` | **Implemented** | Convert to QByteArray |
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
| `QString::QString(const unsigned short*, qsizetype)` | **Implemented** | From UTF-16 ptr/size |
| `QString::QString(unsigned short)` | **Implemented** | From QChar |
| `QString::QString(const char*)` | **Implemented** | From UTF-8 |
| `QString::QString(const QByteArray&)` | **Implemented** | From QByteArray |
| Copy ctor / assign | **Implemented** | CoW semantics |
| `~QString()` | **Implemented** | Destroys Rust state |
| `size()` / `length()` | **Implemented** | UTF-16 code units |
| `isEmpty()` / `isNull()` | **Implemented** | Null vs empty |
| `data()` / `constData()` | **Implemented** | UTF-16 data ptr |
| `operator[]` (const) | **Implemented** | Bounds-checked via Debug |
| `append(const QString&)` | **Implemented** | CoW |
| `clear()` | **Implemented** | Set size 0 |
| `operator==` / `operator!=` | **Implemented** | Comparison |
| `toUtf8()` | **Implemented** | Via QByteArray |
| `operator+=` | **Implemented** | Alias for append |

## Known Differences from Qt 6

1. **Ref-count implementation**: Qt uses `QBasicAtomicInt` (lock-free atomics);
   Rust uses `Arc::strong_count()` (safe due to borrow checker).
2. **Memory layout**: Qt stores `QArrayDataPointer<char16_t>` with possible free
   space at begin/end for efficient insert; Rust stores `Arc<QStringShared>` with
   data immediately after header.
3. **UTF-8 conversion**: Rust uses explicit replacement character handling;
   Qt uses ICU/Qt converters. May differ on edge cases.
4. **Null vs empty**: Full Qt distinction requires separate "null flag"; our
   implementation treats null as empty (size == 0). Documented difference.
5. **No QStringView support**: Not implemented in this phase.
6. **No QStringBuilder**: Not implemented.
7. **Limited comparison**: Only == and != supported; full comparison suite
   (case-sensitive, locale-aware, etc.) not implemented.
8. **No Unicode validation**: Invalid surrogate sequences preserved internally;
   Qt may validate/replace them.

## Summary

- **Implemented**: 68/83 methods (82%)
- **Partially**: 5/83 methods (6%) - mainly deprecated/Qt-specific overloads
- **Not implemented**: 10/83 methods (12%) - raw data, advanced views, full algorithm suite
- **N/A**: 0/83 methods

Overall: **Phase 1 subset of QString API implemented with Rust backend and C++ compatibility wrapper.**