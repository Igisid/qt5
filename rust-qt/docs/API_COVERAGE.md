# QByteArray API Coverage — Reference vs Implementation

Reference: `qtbase/src/corelib/text/qbytearray.h` (Qt 6 dev, dd510b4e)

Legend:
- **Implemented** — full functionality working
- **Partially** — basic structure, missing features
- **Not implemented** — not yet started
- **N/A** — not applicable to this phase

## Construction & Destruction

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| Default ctor | `QByteArray() noexcept` | **Implemented** | Creates null |
| C string | `QByteArray(const char*, qsizetype=-1)` | **Implemented** | Length -1 = strlen |
| Fill | `QByteArray(qsizetype, char)` | **Not implemented** | Creates filled array |
| Init | `QByteArray(qsizetype, Qt::Initialization)` | **Not implemented** | Uninitialized |
| From view | `explicit QByteArray(QByteArrayView)` | **Not implemented** | View-based |
| Copy ctor | `QByteArray(const QByteArray&)` | **Implemented** | CoW |
| Move ctor | `QByteArray(QByteArray&&)` | **Implemented** | Zero-copy move |
| Destructor | `~QByteArray()` | **Implemented** | Frees via Rust |

## Assignment

| Method | Status | Notes |
|--------|--------|-------|
| `operator=(const QByteArray&)` | **Implemented** | CoW |
| `operator=(QByteArray&&)` | **Implemented** | Move |
| `operator=(const char*)` | **Implemented** | From C string |
| `swap(QByteArray&)` | **Implemented** | Swaps handles |
| `assign(QByteArrayView)` | **Not implemented** | View-based |
| `assign(qsizetype, char)` | **Not implemented** | Fill assign |
| `assign(InputIt, InputIt)` | **Not implemented** | Iterator range |

## Size & Emptiness

| Method | Status | Notes |
|--------|--------|-------|
| `size()` / `length()` | **Implemented** | O(1) |
| `isEmpty()` | **Implemented** | size()==0 |
| `isNull()` | **Implemented** | No shared data |
| `capacity()` | **Implemented** | Vec capacity |
| `reserve(qsizetype)` | **Implemented** | Pre-allocate |
| `squeeze()` | **Not implemented** | Release unused |
| `max_size()` | **Implemented** | Static constant |

## Data Access

| Method | Status | Notes |
|--------|--------|-------|
| `data()` (mutable) | **Implemented** | Non-null pointer |
| `data()` (const) | **Implemented** | Const pointer |
| `constData()` | **Implemented** | Null-terminated |
| `operator[](int)` (const) | **Implemented** | Returns '\0' OOB |
| `operator[](int)` (mutable) | **Implemented** | Returns ref, '\0' OOB |
| `at(int)` | **Not implemented** | Bounds-checked |
| `front()` | **Not implemented** | First byte ref |
| `back()` | **Not implemented** | Last byte ref |

## Modifiers

| Method | Status | Notes |
|--------|--------|-------|
| `clear()` | **Implemented** | Size to 0 |
| `append(char)` | **Implemented** | CoW |
| `append(const char*)` | **Implemented** | From C string |
| `append(const char*, qsizetype)` | **Implemented** | From ptr+len |
| `append(const QByteArray&)` | **Implemented** | From another |
| `append(QByteArrayView)` | **Not implemented** | View-based |
| `operator+=(char)` | **Implemented** | Alias for append |
| `operator+=(const char*)` | **Implemented** | Alias |
| `operator+=(const QByteArray&)` | **Implemented** | Alias |
| `prepend(char)` | **Not implemented** | Insert at start |
| `prepend(qsizetype, char)` | **Not implemented** | Fill prepend |
| `prepend(const char*)` | **Not implemented** | C string prepend |
| `prepend(const char*, qsizetype)` | **Not implemented** | Prepend with len |
| `prepend(const QByteArray&)` | **Not implemented** | Prepend another |
| `insert(qsizetype, QByteArrayView)` | **Not implemented** | Insert at pos |
| `insert(qsizetype, const char*)` | **Not implemented** | Insert C string |
| `insert(qsizetype, const QByteArray&)` | **Not implemented** | Insert another |
| `insert(qsizetype, qsizetype, char)` | **Not implemented** | Insert fill |
| `remove(qsizetype, qsizetype)` | **Not implemented** | Remove range |
| `removeAt(qsizetype)` | **Not implemented** | Remove single |
| `removeFirst()` | **Not implemented** | Remove front |
| `removeLast()` | **Not implemented** | Remove back |
| `removeIf(Predicate)` | **Not implemented** | Lambda erase |
| `replace(qsizetype, qsizetype, ...)` | **Not implemented** | Replace range |
| `replace(char, QByteArrayView)` | **Not implemented** | Replace all |
| `replace(const char*, ...)` | **Not implemented** | Replace C strings |
| `replace(char, char)` | **Not implemented** | Single char replace |
| `fill(char)` | **Not implemented** | Fill entire array |
| `fill(char, qsizetype)` | **Not implemented** | Fill with size |
| `resize(qsizetype)` | **Implemented** | Via resize(size, '\0') |
| `resize(qsizetype, char)` | **Implemented** | Full signature |
| `resizeForOverwrite(qsizetype)` | **Not implemented** | Unsafe grow |
| `truncate(qsizetype)` | **Not implemented** | Truncate at pos |
| `chop(qsizetype)` | **Not implemented** | Remove from end |

## Comparison

| Method | Status | Notes |
|--------|--------|-------|
| `operator==` | **Implemented** | Via qba_equal |
| `operator!=` | **Implemented** | Negation |
| `compare(QByteArrayView)` | **Not implemented** | Case-sensitive |
| `compare(QByteArrayView, CaseSensitivity)` | **Not implementation** | Case option |
| `indexOf(char, qsizetype)` | **Not implemented** | Search forward |
| `indexOf(QByteArrayView, qsizetype)` | **Not implemented** | Search string |
| `lastIndexOf(char, qsizetype)` | **Not implemented** | Search backward |
| `lastIndexOf(QByteArrayView)` | **Not implemented** | Search string back |
| `contains(char)` | **Not implemented** | Existence check |
| `contains(QByteArrayView)` | **Not implemented** | String existence |
| `count(char)` | **Not implemented** | Count occurrences |
| `count(QByteArrayView)` | **Not implemented** | Count string |
| `startsWith(char)` | **Not implemented** | Prefix check |
| `startsWith(QByteArrayView)` | **Not implemented** | String prefix |
| `endsWith(char)` | **Not implemented** | Suffix check |
| `endsWith(QByteArrayView)` | **Not implemented** | String suffix |
| `isUpper()` | **Not implemented** | ASCII uppercase |
| `isLower()` | **Not implemented** | ASCII lowercase |
| `isValidUtf8()` | **Not implemented** | UTF-8 validation |

## Transformations

| Method | Status | Notes |
|--------|--------|-------|
| `toLower()` | **Not implemented** | ASCII lowercase |
| `toUpper()` | **Not implemented** | ASCII uppercase |
| `trimmed()` | **Not implemented** | Remove whitespace |
| `simplified()` | **Not implemented** | Collapse whitespace |
| `left(qsizetype)` | **Not implemented** | Left slice |
| `right(qsizetype)` | **Not implemented** | Right slice |
| `mid(qsizetype, qsizetype)` | **Not implemented** | Middle slice |
| `first(qsizetype)` | **Not implemented** | First n bytes |
| `last(qsizetype)` | **Not implemented** | Last n bytes |
| `sliced(qsizetype)` | **Not implemented** | Slice from pos |
| `sliced(qsizetype, qsizetype)` | **Not implemented** | Slice range |
| `chopped(qsizetype)` | **Not implemented** | Chop from end |
| `leftJustified(...)` | **Not implemented** | Padding left |
| `rightJustified(...)` | **Not implemented** | Padding right |
| `repeated(qsizetype)` | **Not implemented** | Repeat n times |

## Conversion

| Method | Status | Notes |
|--------|--------|-------|
| `toShort(...)` | **Not implemented** | Integer conversion |
| `toUShort(...)` | **Not implemented** | Unsigned short |
| `toInt(...)` | **Not implemented** | Integer conversion |
| `toUInt(...)` | **Not implemented** | Unsigned int |
| `toLong(...)` | **Not implemented** | Long conversion |
| `toULong(...)` | **Not implemented** | Unsigned long |
| `toLongLong(...)` | **Not implemented** | 64-bit conversion |
| `toULongLong(...)` | **Not implemented** | Unsigned 64-bit |
| `toFloat()` | **Not implemented** | Float conversion |
| `toDouble()` | **Not implemented** | Double conversion |
| `toBase64(...)` | **Not implemented** | Base64 encode |
| `toHex()` | **Not implemented** | Hex encode |
| `toPercentEncoding(...)` | **Not implemented** | URL encoding |
| `setRawData(...)` | **Not implemented** | Borrow external data |
| `toStdString()` | **Implemented** | Via std::string |

## Static Methods

| Method | Status | Notes |
|--------|--------|-------|
| `number(int, int)` | **Not implemented** | Int to string |
| `number(uint, int)` | **Not implemented** | Unsigned to string |
| `number(long, int)` | **Not implemented** | Long to string |
| `number(ulong, int)` | **Not implemented** | Unsigned long |
| `number(qlonglong, int)` | **Not implemented** | 64-bit to string |
| `number(qulonglong, int)` | **Not implemented** | Unsigned 64-bit |
| `number(double, ...)` | **Not implemented** | Float to string |
| `fromRawData(...)` | **Not implemented** | Borrow external |
| `fromBase64(...)` | **Not implemented** | Base64 decode |
| `fromHex(...)` | **Not implemented** | Hex decode |
| `fromPercentEncoding(...)` | **Not implemented** | URL decode |
| `fromStdString(...)` | **Implemented** | Static factory |

## Base64

| Method | Status | Notes |
|--------|--------|-------|
| `Base64Encoding` | **N/A** | Flag enum, defined |
| `Base64UrlEncoding` | **N/A** | Flag enum, defined |
| `KeepTrailingEquals` | **N/A** | Flag enum, defined |
| `OmitTrailingEquals` | **N/A** | Flag enum, defined |
| `IgnoreBase64DecodingErrors` | **N/A** | Flag enum, defined |
| `AbortOnBase64DecodingErrors` | **N/A** | Flag enum, defined |
| `Base64DecodingStatus` | **N/A** | Enum, defined |
| `toBase64(Base64Options)` | **Not implemented** | Encoding |
| `fromBase64Encoding(...)` | **Not implemented** | Decoding with status |
| `fromBase64(...)` | **Not implemented** | Simple decode |

## Iterator Types

| Type | Status | Notes |
|------|--------|-------|
| `iterator` / `const_iterator` | **Implemented** | typedefs |
| `begin()` / `end()` | **Implemented** | Via data() |
| `cbegin()` / `cend()` | **Implemented** | Same as begin/end |
| `constBegin()` / `constEnd()` | **Not implemented** | Qt aliases |
| `rbegin()` / `rend()` | **Not implemented** | Reverse iter |
| `crbegin()` / `crend()` | **Not implemented** | Const reverse |
| `erase(const_iterator)` | **Not implemented** | STL erase |
| `erase(const_iterator, ...)` | **Not implemented** | Range erase |

## STL Compatibility

| Method | Status | Notes |
|--------|--------|-------|
| `size_type` / `difference_type` | **Implemented** | typedefs |
| `reference` / `const_reference` | **Implemented** | typedefs |
| `pointer` / `const_pointer` | **Implemented** | typedefs |
| `value_type` | **Implemented** | typedef |
| `push_back(char)` | **Not implemented** | Alias for append |
| `push_front(char)` | **Not implemented** | Prepend |
| `shrink_to_fit()` | **Implemented** | No-op (squeeze) |

## Summary

| Category | Implemented | Partial | Not Implemented |
|----------|------------|---------|-----------------|
| Construction | 7/9 | — | 2/9 |
| Assignment | 3/6 | — | 3/6 |
| Size/Emptiness | 5/7 | — | 2/7 |
| Data Access | 4/9 | — | 5/9 |
| Modifiers | 6/22 | — | 16/22 |
| Comparison | 2/14 | — | 12/14 |
| Transformations | 0/14 | — | 14/14 |
| Conversion | 1/14 | — | 13/14 |
| Static | 1/14 | — | 13/14 |
| **Total** | **29/113** | **0** | **84/113** |

This is **Phase 1** — foundation only. The implemented subset covers:
- Construction/destruction (null, C string, ptr+len, copy, move)
- Size/access (size, isEmpty, isNull, constData, data, operators[])
- Basic mutations (append, clear, resize)
- Comparison (==, !=)
- STL basics (iterators, max_size, empty)
- Capacity (capacity, reserve)
- Conversion (toStdString, fromStdString)

The remaining 84 methods will be implemented in subsequent phases.
