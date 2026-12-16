# QString Implementation Documentation

## Internal Representation

### Rust Structure

```rust
struct QStringShared {
    size: usize,          // Logical size in UTF-16 code units (excludes trailing NUL)
    capacity: usize,     // Allocated capacity of Vec (includes trailing NUL)
    flags: u32,          // Qt ArrayOptions flags (currently unused)
    data: Vec<u16>,      // UTF-16 code units with trailing NUL at index `size`
}

#[derive(Clone)]
pub struct QString {
    shared: Option<Arc<QStringShared>>,
}
```

### Key invariants:

1. **`data` always includes a trailing NUL code unit at index `size`**.
   This ensures `constData()` always returns a valid null-terminated pointer.

2. **`size` is measured in UTF-16 code units** (not Unicode code points).
   Supplementary Unicode characters (U+10000 and above) use two code units
   (surrogate pairs). The size counts each code unit separately.

3. **Supplementary characters occupy two UTF-16 code units** (high surrogate +
   low surrogate). Both code units are stored consecutively, and `size` increases
   by 2 for each supplementary character.

4. **Unpaired surrogates must not be silently lost** in internal storage.
   If a surrogate pair is broken, both code units are preserved individually.

5. **Embedded null characters are preserved**.
   The internal storage can contain `0x0000` code units within the string data,
   and they are distinguished from the trailing NUL terminator.

6. **Null versus empty**:
   - **Null**: `shared.is_none()` — default-constructed QString, or created from
     a null pointer. `is_null()` returns true.
   - **Empty**: `shared.is_some() && size == 0` — explicitly created empty string.
     `is_null()` returns false, `is_empty()` returns true.
   - A null string is always empty (size == 0), but an empty string is not always null.
   - The distinction is: null means "no data was provided", empty means "size is 0".

### Copy-on-Write (CoW)

- **Copies are O(1)**: `QString` copy constructor and assignment operator use
  `Arc::clone()`, which is an atomic increment of the reference count. No data
  is duplicated.
- **Mutation triggers detach**: Before any mutation (append, clear, insert, etc.),
  `ensure_unique()` checks `Arc::strong_count()`. If the Arc is shared (strong
  count > 1), the data is detached by cloning the `StringfShared` and its `data`
  Vec, and the Arc is replaced with a new unique reference.
- **After detach**, the caller owns the data exclusively and can mutate it
  without affecting other `QString` instances that shared the original data.

### Memory Layout Example

For `QString a("Hello")`:
```
data:   [ H,  e,  l,  l,  o,  \0,  ... ]
        0    1    2    3    4    5
size = 5, capacity = 6 (or more, depending on allocator)
```

After `a.append(" World")`:
```
data:   [ H,  e,  l,  l,  o,  ' ', W,  o,  r,  l,  d,  \0,  ... ]
                    0    1    2    3    4    5    6    7    8    9   10  11
size = 11, capacity = 12 (or more)
```

If `b = a; a.append("!");`, then `b` still has the original data and `a`
has its own copy.

### Unicode Handling

- **UTF-16 semantics**: `size()` returns the number of UTF-16 code units.
  Supplementary characters (U+10000 ~ U+10FFFF) use two code units (surrogate
  pairs: high surrogate in 0xD800-0xDBFF range, low surrogate in 0xDC00-0xDFFF
  range).
- **Unpaired surrogates**: If the input contains an unpaired high or low
  surrogate, it is stored as-is without validation. The internal storage preserves
  the raw code units.
- **Embedded nulls**: Null characters (U+0000) at positions other than `size` are
  preserved. The trailing NUL at index `size` is the terminator; embedded NULs
  are data.
- **UTF-8 conversion** (`toUtf8()`): Converts UTF-16 to UTF-8, handling surrogate
  pairs correctly. Invalid surrogate sequences produce the Unicode replacement
  character U+FFFD.
- **fromUtf8()**: Converts UTF-8 to UTF-16. Invalid UTF-8 sequences are replaced
  with U+FFFD. The conversion uses Rust's `str::from_utf8_lossy` logic with
  explicit replacement character handling.

### FFI (C ABI)

All exported functions follow these conventions:

- **No Rust types exposed**: All types are `void*`, `c_char`, `c_int`, `c_size_t`,
  `c_uchar`, `u16`.
- **Opaque handles**: QString state accessed via `QStringHandle` returned by
  `qstr_new*` functions.
- **Explicit destruction**: Every `qstr_new*` must be matched by exactly one
  `qstr_destroy`.
- **Panic-safe**: All `#[unsafe(no_mangle)]` functions wrapped in
  `std::panic::catch_unwind` to prevent Rust panics from crossing the FFI
  boundary.
- **Thread safety**: Individual handles are NOT thread-safe for concurrent access.
  `Arc` provides thread-safe sharing, but FFI handles are raw pointers.
- **Const correctness**: `qstr_const_data()` returns `const u16*`. `qstr_data()`
  returns `mut u16*` (unstable after mutation).
- **Error handling**: All FFI functions return safe defaults on error (null,
  0, etc.). No error strings or exception throwing.

### C++ Compatibility Wrapper

The `QString` C++ wrapper header (`cpp/qtcore/include/QtCore/QString.h`) provides:

- **Opaque handle**: `void* m_handle` pointing to the Rust `QStringHandle`.
- **Forwarding**: All operations forward to the Rust implementation via C ABI.
- **Copy/move semantics**: Copy constructor and assignment share data (CoW).
  First mutation triggers deep copy. Move constructor/assignment transfers
  ownership.
- **Destruction**: Destructor calls `qstr_destroy()` to free Rust state.
- **toUtf8()**: Uses the existing `QByteArray` Rust API for the conversion.
- **No independent byte buffer**: The wrapper does not own its own byte buffer;
  all byte storage is in the Rust backend.

### Supported API Subset

The following Qt 6 QString methods are implemented in this phase:

**Construction and ownership:**
- Default constructor (creates null string)
- From UTF-16 data (code unit pointer + size, -1 for null-terminated)
- From single QChar (u16 code unit)
- From UTF-8 data (with replacement character handling)
- From Latin-1 data (byte-by-byte conversion)
- Copy constructor (CoW)
- Move constructor (zero-copy)
- Move assignment (zero-copy)
- Destructor (frees Rust state)
- Copy assignment (CoW)

**Basic operations:**
- `size()` / `length()` — returns UTF-16 code unit count
- `isEmpty()` — returns true if size == 0
- `isNull()` — returns true if shared data is None
- `clear()` — sets size to 0 (CoW)
- `append(const QString&)` — appends another string (CoW)
- `operator+=` — alias for append
- `operator==` / `operator!=` — equality/inequality comparison
- `constData()` — null-terminated UTF-16 data pointer
- `utf16Data()` — same as constData()
- `data()` — mutable UTF-16 data pointer

**Encoding conversion:**
- `toUtf8()` — converts to QByteArray (UTF-8)
- `fromUtf8()` — static factory from UTF-8
- `fromUtf16()` — static factory from UTF-16 code units
- UTF-16 data access via `utf16()` / `constData()`

**Unsupported API (documented limitations):**
- QStringView, QAnyStringView integration
- Full QChar implementation (methods, validators, etc.)
- QStringBuilder expression templates
- Regular expression operations
- Splitting, tokenization
- Advanced Unicode operations (normalization, case folding, etc.)
- Latin-1 optimization flag
- Full surrogate pair validation
- All QChar::category(), ::script(), ::joiningType(), etc.

## Build Commands

### Build the Rust library

```bash
cd /home/igor/Dev/Qt/qt5/rust-qt
cargo build --lib  # Builds qt-ffi + qt-core
```

### Build the C++ compatibility library

```bash
cd /home/igor/Dev/Qt/qt5/rust-qt
cmake --build build/  # Or: cmake -B build -S . && cmake --build build
```

### Build a C++ test executable

```bash
cd /home/igor/Dev/Qt/qt5/rust-qt
cmake --build build --target qbytearray_test  # Builds existing test
# To build a new QString test:
# add_executable(qstring_test tests/cpp/qstring_test.cpp)
# target_link_libraries(qstring_test PRIVATE qtrust_qtcore)
```