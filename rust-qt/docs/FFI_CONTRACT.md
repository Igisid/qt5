# FFI Contract — QByteArray C ABI Functions

## General Rules

1. **No Rust types exposed** — all types are `void*`, `c_char`, `c_int`, `size_t`
2. **Opaque handles** — QByteArray state accessed via `void*` returned by `qba_new*`
3. **Explicit destruction** — every `qba_new*` must be matched by exactly one `qba_destroy`
4. **No panics across boundary** — all `#[unsafe(no_mangle)]` functions wrapped in `catch_unwind`
5. **No C++ exceptions into Rust** — C++ side must not throw; Rust side cannot receive exceptions
6. **No shared mutable state** — all operations take explicit `void*` handles
7. **Thread safety** — individual handles are NOT thread-safe; shared ownership via Qt's parent system needed for cross-thread
8. **Const correctness** — `const_data()` returns `const char*`; `data()` returns `char*` (unstable after mutation)

## Function Reference

### Creation

```c
// Create null QByteArray
void* qba_new();
// Lifetime: must call qba_destroy()
// Panic-safe: YES
// Thread: safe (no shared state)

// Create from null-terminated C string. Copies data.
void* qba_new_from_cstr(const char* str);
// Safety: str must be null-terminated or NULL
// If str is NULL → returns null handle
// Lifetime: must call qba_destroy()
// Panic-safe: YES

// Create from raw pointer and length. Copies data.
void* qba_new_from_ptr(const unsigned char* data, size_t len);
// Safety: data must point to at least len bytes, or data==NULL && len==0
// If data==NULL && len>0 → undefined (caller error)
// Lifetime: must call qba_destroy()
// Panic-safe: YES
```

### Clone / Destroy

```c
// Deep-logical clone. Returns new handle with shared data (CoW).
void* qba_clone(void* handle);
// Safety: handle must be a valid handle from this crate
// If handle is NULL → returns NULL
// Lifetime: must call qba_destroy() on the returned handle
// Panic-safe: YES

// Destroy a QByteArray handle. Frees Rust memory.
void qba_destroy(void* handle);
// Safety: handle must be from this crate
// If handle is NULL → no-op
// Panic-safe: YES
```

### Accessors

```c
// Get logical size (excludes trailing NUL)
int qba_size(void* handle);
// Safety: handle must be valid
// If NULL → returns 0
// Return: number of bytes, or 0

// Check if empty (size == 0). Null and empty are both true.
int qba_is_empty(void* handle);
// Safety: handle must be valid
// If NULL → returns 1 (true)

// Check if null (default-constructed, no data)
int qba_is_null(void* handle);
// Safety: handle must be valid
// If NULL → returns 1 (true)
// Note: a null array is always empty; an empty array is not always null
```

### Data Access

```c
// Get const data pointer. Always null-terminated.
// For null arrays → returns pointer to static '\0'
const char* qba_const_data(void* handle);
// Safety: handle must be valid
// Lifetime: pointer valid until handle is destroyed or mutated
// For null arrays: pointer to a static '\0' (valid forever)
// For non-null: pointer to internal buffer (invalid after mutation)

// Get mutable data pointer. For null arrays → returns NULL.
unsigned char* qba_data(void* handle);
// Safety: handle must be valid
// WARNING: any mutation invalidates this pointer
```

### Mutators

```c
// Append a single byte
void qba_append_byte(void* handle, unsigned char byte);
// Safety: handle must be valid
// CoW: if shared, detaches before mutating
// Panic-safe: YES

// Append from buffer
void qba_append(void* handle, const unsigned char* data, size_t len);
// Safety: handle must be valid; data must point to at least len bytes
// If data is NULL or len is 0 → no-op
// CoW: if shared, detaches before mutating
// Panic-safe: YES

// Clear (set size to 0)
void qba_clear(void* handle);
// Safety: handle must be valid
// CoW: if shared, detaches before mutating
// Panic-safe: YES

// Resize array. Grow fills with fill_byte. Shrink truncates.
void qba_resize(void* handle, int new_size, unsigned char fill_byte);
// Safety: handle must be valid
// If new_size < 0 → clears (equivalent to clear())
// CoW: if shared, detaches before mutating
// Panic-safe: YES
```

### Comparison

```c
// Compare two QByteArrays for equality
int qba_equal(void* handle_a, void* handle_b);
// Safety: both handles must be valid
// Returns: 1 if equal, 0 if not
// Two null handles are equal
// Null vs non-null is not equal
// Panic-safe: YES
```

### Capacity

```c
// Get allocated capacity (in bytes)
size_t qba_capacity(void* handle);
// Safety: handle must be valid
// If NULL → returns 0

// Reserve capacity. Does not change size.
void qba_reserve(void* handle, size_t new_capacity);
// Safety: handle must be valid
// If new_capacity is 0 → no-op
// CoW: if shared, detaches before mutating
// Panic-safe: YES
```

## Ownership Rules

```
qba_new()         → caller owns returned handle
qba_new_from_xxx() → caller owns returned handle
qba_clone()       → caller owns returned handle
qba_destroy()     → destroys the handle, caller no longer owns it

Every successful call to qba_new* or qba_clone MUST be matched
by exactly one call to qba_destroy.
```

## Memory Model

```
Rust QByteArray structure:
┌─────────────────────┐
│ Arc<QByteArrayShared>│  ← reference-counted shared data
│  ┌────────────────┐  │
│  │ size: usize    │  │  ← logical size (excludes trailing NUL)
│  │ capacity: usize│  │  ← Vec capacity
│  │ flags: u32     │  │
│  │ data: Vec<u8>  │  │  ← [byte0, byte1, ..., byteN, NUL]
│  └────────────────┘  │
└─────────────────────┘

C++ QByteArray:
┌──────────────────┐
│ void* m_handle    │  ← points to Rust QByteArray
└──────────────────┘
```

## Threading

- Each handle is **NOT thread-safe** for concurrent access
- `Arc` provides thread-safe sharing, but FFI handles are raw pointers
- For cross-thread usage, synchronize at the C++ layer (e.g., QMutex)
- `catch_unwind` prevents Rust panics from propagating across threads

## Error Handling

- No return codes for most operations — invalid handles are silently no-ops
- `qba_equal` returns 0/1; `qba_size` returns 0 for invalid handles
- Panic recovery: all FFI functions catch panics and return safe defaults
- No error strings or exception throwing
