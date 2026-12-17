# QByteArray Implementation — Rust Backend

## Internal Representation

### Rust Structure

```rust
struct QByteArray {
    shared: Option<Arc<QByteArrayShared>>,
}

struct QByteArrayShared {
    size: usize,      // Logical size (excludes trailing NUL)
    capacity: usize,  // Allocated capacity of Vec
    flags: u32,       // Qt ArrayOptions (reserved)
    data: Vec<u8>,    // [byte0, ..., byteN-1, NUL]
}
```

**Key invariant:** `data` always includes a trailing NUL byte at index `size`.
This ensures `constData()` always returns a valid null-terminated pointer.

### Qt Comparison

Qt 6's `QByteArray` uses `QArrayDataPointer<char>`:

```cpp
// Qt internal:
class QByteArray {
    using DataPointer = QArrayDataPointer<char>;
    DataPointer d;
    // d contains: header (QTypedArrayData<char>*), ptr (char*), size (qsizetype)
};

struct QArrayData {
    QBasicAtomicInt ref_;
    ArrayOptions flags;
    qsizetype alloc;
};
```

### Mapping

| Qt Concept | Rust Implementation | Notes |
|-----------|-------------------|-------|
| `QArrayDataPointer<char>` | `Option<Arc<QByteArrayShared>>` | Arc for ref-counting |
| `QArrayData::ref_` | `Arc::strong_count()` | Automatic via Arc |
| `QArrayData::flags` | `QByteArrayShared.flags` | Currently unused |
| `QArrayData::alloc` | `Vec::capacity()` | Automatic |
| Null QByteArray | `None` | No Arc, no allocation |
| Empty QByteArray | `Some(Arc{size:0, ...})` | Arc exists, size=0 |

## Copy-on-Write (CoW)

### Qt Semantics

In Qt, `QArrayDataPointer::detach()` checks `ref_ > 1`. If true, it clones
the entire `QArrayData` + data. The clone starts with `ref_ = 1`.

### Rust Implementation

```rust
fn ensure_unique(&mut self) {
    if let Some(arc) = &self.shared {
        if Arc::strong_count(arc) > 1 {
            // Shared → clone
            let detached = arc.detach();
            self.shared = Some(Arc::new(detached));
        }
        // Not shared → mutate in place
    }
}
```

**Difference from Qt:** Qt uses atomic ref-counting; Rust uses `Arc::strong_count()`
which is NOT atomic but is safe because the Rust borrow checker ensures exclusive
access to `&mut QByteArray` when mutating.

### Observable Behavior

```
QByteArray a("Hello");   // a: Arc{size:5, data:[H,e,l,l,o,NUL]}
QByteArray b = a;        // b: same Arc (strong_count=2)
a.append('!');           // a detaches, b keeps old Arc
// a: Arc{size:6, data:[H,e,l,l,o,!,NUL]} (new)
// b: Arc{size:5, data:[H,e,l,l,o,NUL]}   (unchanged)
```

This matches Qt's observable behavior exactly.

## Trailing NUL Handling

### Design Decision

Qt guarantees that `constData()` returns a null-terminated string. To maintain
this invariant in Rust, every operation that modifies data ensures the trailing
NUL is correct:

| Operation | NUL handling |
|-----------|-------------|
| `from_slice(data)` | Copies data + adds trailing NUL |
| `append_byte(byte)` | Removes old NUL, adds byte, adds new NUL |
| `append_slice(data)` | Removes old NUL, adds all bytes, adds new NUL |
| `clear()` | Sets `data[0] = NUL`, `size = 0` |
| `resize(new_size, fill)` | Truncates or extends, always sets NUL at `data[new_size]` |

### Memory Layout

For `QByteArray a("Hello")`:
```
  data:   [ H,  e,  l,  l,  o,  \0,  ...garbage...]
            0    1    2    3    4    5
  size = 5, capacity = 6 (or more, depending on allocator)
```

After `a.resize(3)`:
```
  data:   [ H,  e,  l,  \0,  o,  \0,  ...garbage...]
            0    1    2    3    4    5
  size = 3, capacity = 6 (unchanged)
```

`constData()` returns pointer to `data[0]`, which is "Hel\0..." — correctly
null-terminated at position 3.

## Performance Characteristics

| Operation | Complexity | Notes |
|-----------|-----------|-------|
| `new()` (null) | O(1) | No allocation |
| `from_cstr(s)` | O(n) | String length n |
| `clone()` (copy ctor) | O(1) | Arc::clone = atomic increment |
| `size()` | O(1) | Field access |
| `isEmpty()` | O(1) | Comparison |
| `isNull()` | O(1) | Option check |
| `constData()` | O(1) | Pointer access |
| `append(byte)` | O(1) amortized | CoW check + Vec push |
| `append(slice)` | O(n) | CoW check + Vec extend |
| `clear()` | O(1) | Set size to 0 |
| `resize(n)` | O(n) | Resize Vec |
| `capacity()` | O(1) | Field access |
| `reserve(n)` | O(n) | Vec reserve |
| Destruct | O(1) | Arc drop (freed when count reaches 0) |

### Comparison with Qt

| Aspect | Qt 6 | Rust Impl | Match? |
|--------|------|-----------|--------|
| Copy ctor | O(1) CoW | O(1) Arc clone | ✓ |
| Detach on mutation | Atomic ref count | Arc::strong_count | ✓ (same observable behavior) |
| `constData()` NUL | Trailing NUL stored | Trailing NUL stored | ✓ |
| `size()` | Stored field | Stored field | ✓ |
| Append amortized | Exponential growth | Vec exponential growth | ✓ |

## Known Differences from Qt

1. **Ref-count implementation:** Qt uses `QBasicAtomicInt` (lock-free atomics);
   Rust uses `Arc::strong_count()` (which is also atomic under the hood, but
   the Rust API guarantees no races due to borrow checking).

2. **Memory layout:** Qt stores `QArrayData` header before data pointer;
   Rust stores everything inside `QByteArrayShared` (a single allocation).

3. **Capacity reservation flags:** Qt stores `CapacityReserved` flag in
   `QArrayData::flags`; Rust has the field but does not use it yet.

4. **Free space management:** Qt's `QArrayDataPointer` supports free space at
   beginning/end for efficient `prepend()`; Rust does not implement this yet.

5. **Embedded null bytes in C string construction:** Qt's `from_cstr` stops at
   the first NUL; our implementation uses `CStr::from_ptr` which does the same.
   For explicit byte arrays with embedded NULs, use `from_ptr(ptr, len)`.

6. **`clear()` nullness:** Qt 6's `QByteArray::clear()` makes the byte array
   null (`isNull() == true`); the Rust implementation keeps a non-null empty
   shared buffer (`isNull() == false`, `isEmpty() == true`). This difference
   was observed by the optional differential probe and is excluded from its
   normalized comparison.

## Test Coverage

| Test | What it verifies |
|------|-----------------|
| default_is_null | Null constructor creates null |
| from_cstr | C string copies correctly |
| from_cstr_null | NULL cstr → null |
| from_ptr_and_len | Raw pointer copies correctly |
| const_data_null | Null array returns static NUL |
| const_data_nonnull | Non-null returns correct pointer |
| copy_is_coW | Copy shares, mutation detaches |
| append | Single and multiple byte append |
| clear | Size becomes 0 |
| resize_truncate | Shrinking preserves data |
| resize_grow | Growing fills with byte |
| embedded_nulls | NUL bytes preserved |
| equality | == works for equal/diff/null |
| detach_preserves_data | CoW preserves original on mutation |
| capacity | Capacity tracked correctly |
