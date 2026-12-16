# QMetaType Implementation — Rust Backend

## 1. Registry Architecture

### Overview

The QMetaType system is implemented as a Rust-owned type registry with C++ template adapters supplying type-specific operations. The architecture separates:

1. **Type metadata** — owned by Rust (`TypeDescriptor`)
2. **Type operations** — owned by C++ templates (`TypeOperations<T>`)
3. **Registry state** — global `Mutex<TypeRegistry>` in Rust

### TypeRegistry Structure

```
TypeRegistry
├── builtins: HashMap<i32, TypeDescriptor>   // Pre-registered built-in types
├── custom_types: HashMap<i32, TypeDescriptor>  // User-registered custom types
├── custom_operations: HashMap<i32, TypeOperationsHandle> // C++ callback handles
├── next_user_id: i32                        // Next ID for custom types (starts at 65536)
└── name_to_id: HashMap<String, i32>         // Name lookup cache
```

### Thread Safety

- **Read access:** Concurrent reads via `Mutex<TypeRegistry>`
- **Write access:** Serialized via mutex lock
- **No cross-boundary locks:** Registry lock is never held while invoking C++ callbacks

## 2. TypeDescriptor

Each registered type has a `TypeDescriptor` containing:

```rust
pub struct TypeDescriptor {
    pub type_id: i32,          // Unique identifier (built-in or 65536+)
    pub name: String,           // Canonical type name
    pub size: usize,            // sizeof(T)
    pub alignment: usize,       // alignof(T)
    pub flags: TypeFlags,       // Bit flags from TypeFlags
    pub is_registered: bool,    // Whether registered in global registry
}
```

### TypeFlags

```rust
bitflags! {
    const NEEDS_CONSTRUCTION       = 0x0001;  // Non-trivial default ctor
    const NEEDS_DESTRUCTION        = 0x0002;  // Non-trivial dtor
    const RELOCATABLE_TYPE         = 0x0004;  // Safe memcpy relocation
    const POINTER_TO_QOBJECT       = 0x0008;  // Pointer to QObject subclass
    const IS_ENUMERATION           = 0x0010;  // Enumeration type
    const IS_POINTER               = 0x0800;  // Pointer type
    const NEEDS_COPY_CONSTRUCTION  = 0x4000;  // Non-trivial copy ctor
    const NEEDS_MOVE_CONSTRUCTION  = 0x8000;  // Non-trivial move ctor
}
```

## 3. Registration

### Built-in Types

Built-in types are registered at registry creation time via `create_builtin_descriptors()`. Supported types:

| Type ID | Name | Rust Type | Size |
|---------|------|-----------|------|
| 1 | bool | `bool` | 1 |
| 2 | int | `i32` | 4 |
| 3 | uint | `u32` | 4 |
| 4 | long long | `i64` | 8 |
| 5 | unsigned long long | `u64` | 8 |
| 6 | double | `f64` | 8 |
| 32 | long | `i64` | 8 |
| 33 | short | `i16` | 2 |
| 34 | char | `char` | 4 |
| 35 | unsigned long | `u64` | 8 |
| 36 | unsigned short | `u16` | 2 |
| 37 | unsigned char | `u8` | 1 |
| 38 | float | `f32` | 4 |
| 39 | QObject* | `*mut c_void` | 8 |
| 40 | signed char | `i8` | 1 |
| 43 | void | (none) | 0 |
| 51 | nullptr_t | (type only) | 0 |
| 56 | char16_t | `u16` | 2 |
| 57 | char32_t | `u32` | 4 |
| 31 | void* | `*mut c_void` | 8 |
| 12 | QByteArray | `QByteArray` | varies |
| 10 | QString | (placeholder) | 24 |

### Custom Types

Custom types are registered via C++ template instantiation:

```cpp
// In user code:
Q_DECLARE_METATYPE_CUSTOM(MyType);

// This expands to:
template <> struct QtPrivate::QMetaTypeId2<MyType> {
    static int qt_metatype_id() {
        static int s_id = qRegisterMetatype<MyType>("MyType");
        return s_id;
    }
};
```

The template creates a static `QmtTypeOperations` struct with C-compatible function pointers for:
- Default construction
- Copy construction
- Move construction
- Destruction
- Equality comparison

This struct pointer is passed to `qmt_register_type()` which stores it in the Rust registry.

## 4. Built-in Types

Built-in types are identified by fixed numeric IDs matching Qt 6 exactly. The range 0–63 is reserved for primitive/core types, 0x1000–0x1017 for GUI types, and 0x2000 for Widgets types.

User-defined types start at `QMetaType::User` (65536).

## 5. C++ Callbacks

### QmtTypeOperations Structure

```cpp
struct QmtTypeOperations {
    uint size;
    ushort alignment;
    uint flags;
    void (*default_constructor)(const struct QmtTypeOperations*, void*);
    void (*copy_constructor)(const struct QmtTypeOperations*, void*, const void*);
    void (*move_constructor)(const struct QmtTypeOperations*, void*, void*);
    void (*destructor)(const struct QmtTypeOperations*, void*);
    void (*compare_equality)(const struct QmtTypeOperations*, const void*, const void*, int*);
};
```

### Exception Safety

All C++ callbacks are `noexcept`. Any exception thrown inside a callback will terminate the process (standard C++ behavior for `noexcept`). The template adapter does not explicitly catch exceptions because:

1. `noexcept` functions cannot propagate exceptions
2. If an exception escapes a `noexcept` function, `std::terminate` is called
3. This is the standard Qt approach for FFI callbacks

## 6. C ABI Function Inventory

| Function | Purpose | Returns |
|----------|---------|---------|
| `qmt_init_registry()` | Initialize global registry | void |
| `qmt_descriptor(type_id)` | Get type metadata | `QmtDescriptor*` or NULL |
| `qmt_type_name(type_id)` | Get type name string | `const char*` or NULL |
| `qmt_size_of(type_id)` | Get type size | `size_t` |
| `qmt_align_of(type_id)` | Get type alignment | `size_t` |
| `qmt_type_flags(type_id)` | Get type flags | `uint` |
| `qmt_is_registered(type_id)` | Check if registered | `int` (0/1) |
| `qmt_from_name(name)` | Find type by name | `int` type ID or 0 |
| `qmt_register_type(name, ops)` | Register custom type | `int` type ID or 0 |
| `qmt_unregister_type(type_id)` | Unregister custom type | `int` (0/1) |
| `qmt_get_type_operations(type_id)` | Get operations handle | `void*` or NULL |
| `qmt_create(type_id, copy)` | Allocate + construct | `void*` or NULL |
| `qmt_destroy(type_id, data)` | Destruct + deallocate | void |
| `qmt_construct(where, type_id, copy)` | Placement new | `void*` or NULL |
| `qmt_destruct(type_id, data)` | In-place destruction | void |
| `qmt_copy(type_id, dst, src)` | Copy value | `int` (0 or -1) |
| `qmt_move(type_id, dst, src)` | Move value | `int` (0 or -1) |
| `qmt_equals(type_id, lhs, rhs)` | Compare values | `int` (1/0/-1) |
| `qmt_is_default_constructible(id)` | Check capability | `int` (0/1) |
| `qmt_is_copy_constructible(id)` | Check capability | `int` (0/1) |
| `qmt_is_move_constructible(id)` | Check capability | `int` (0/1) |
| `qmt_is_destructible(id)` | Check capability | `int` (0/1) |
| `qmt_is_equality_comparable(id)` | Check capability | `int` (0/1) |
| `qmt_custom_type_count()` | Count custom types | `int` |
| `qmt_next_user_id()` | Next available ID | `int` |

## 7. Memory Ownership Model

### Allocation

| Operation | Allocator | Free |
|-----------|-----------|------|
| `qmt_create()` | Rust `std::alloc::alloc` | `qmt_destroy()` frees |
| `qmt_construct()` | Caller provides storage | Caller manages |

### Construction

- **Default construction:** For trivially constructible types, memory is zero-initialized via `alloc_zeroed`. For non-trivial types, C++ callbacks are invoked.
- **Copy construction:** Byte-level memcpy for trivially copyable types; C++ callbacks for non-trivial types.
- **Move construction:** Byte-level memcpy (equivalent to `memcpy` + source destruction).

### Destruction

- **Destruct:** Invokes C++ destructor for non-trivially destructible types. For trivial types, no-op.
- **Destroy:** Calls `destruct()` then deallocates memory.

### Alignment

All allocations use `std::alloc::Layout::from_size_align(size, max(16, alignment))` to ensure at least 16-byte alignment. Types with higher alignment requirements (e.g., 128-byte) are respected.

## 8. Type Flags

Flags are derived from C++ type traits via template specialization:

| Flag | Derived From | Set When |
|------|-------------|----------|
| NEEDS_CONSTRUCTION | `!is_trivially_default_constructible_v<T>` | Non-trivial default ctor |
| NEEDS_DESTRUCTION | `!is_trivially_destructible_v<T>` | Non-trivial dtor |
| NEEDS_COPY_CONSTRUCTION | `!is_trivially_copy_constructible_v<T>` | Non-trivial copy ctor |
| NEEDS_MOVE_CONSTRUCTION | `!is_trivially_move_constructible_v<T>` | Non-trivial move ctor |
| RELOCATABLE_TYPE | `is_trivially_copyable_v<T>` | Trivially copyable |

For built-in types, flags are hardcoded based on known C++ type properties.

## 9. Concurrency

- **Registry:** Protected by `Mutex<TypeRegistry>`
- **C++ operations:** Static `QmtTypeOperations` structs are thread-safe (Meyer's singleton)
- **Type lookups:** Read-only after initialization, safe from multiple threads
- **Registration:** Serialized through mutex

## 10. Known Differences from Qt 6

### Differences

1. **No QVariant integration** — This implementation does not include QVariant. The registry is designed to be used by a future QVariant implementation.

2. **No type conversion** — Custom type conversion (`registerConverter`, `convert`) is not implemented.

3. **Simplified equality** — Equality comparison uses byte-level comparison for built-in types and C++ `operator==` for custom types (if registered). Full `QPartialOrdering` support is deferred.

4. **No QMetaObject integration** — The `metaObject()` method returns NULL for all types. Gadget and enum support requires QObject integration.

5. **No serialization** — `save()`/`load()` with QDataStream not implemented.

6. **Limited type names** — Custom type names use the macro stringified name (`#TYPE`). Full demangled names require additional tooling.

### Non-Differences

- Type IDs match Qt 6 exactly for all supported built-in types
- Size and alignment queries return values consistent with the compilation platform
- The User type ID starts at 65536, matching Qt 6
- Type flags use the same bit positions as Qt 6

## 11. Future QVariant Integration

The registry is designed to support QVariant through:

1. **Value storage:** `QVariant::Private` will store a `type_id` and a `void*` pointer to heap-allocated storage.

2. **Type-erased operations:** All construction, copying, moving, and destruction goes through the registered type operations:
   ```rust
   // Example: copy value from one variant to another
   let desc = registry.lock().unwrap().get(src_type_id);
   if let Some(d) = desc {
       unsafe {
           let ops = d.operations.unwrap();
           ops.copy_constructor(ops.handle, dst_ptr, src_ptr);
       }
   }
   ```

3. **Inline storage:** For types with `size <= 24 && alignment <= 8`, storage will be inlined in the variant to avoid heap allocation.

4. **Type coercion:** The registry will be queried for compatible type conversions at runtime.

## 12. Architectural Decisions

### Why Rust owns the registry

- **Type safety:** Rust's borrow checker prevents use-after-free and double-free bugs in the registry
- **Memory safety:** RAII ensures all allocated memory is freed
- **Concurrency:** `Mutex` provides simple, correct thread safety
- **Type metadata:** Rust can compute sizeof/alignof at compile time

### Why C++ provides operations

- **Template magic:** C++ templates can generate operations for any user type
- **Placement new:** C++ provides `::new (ptr) T()` for placement construction
- **Destructors:** C++ knows exactly which destructor to call for any type
- **Standard traits:** `is_trivially_copyable`, etc., are compile-time C++ traits

### Why C ABI boundary

- **Zero overhead:** No intermediate layer between C++ user code and Rust registry
- **Compatibility:** C ABI is stable and universal
- **Debugging:** C-compatible structures can be inspected in GDB/LLDB
- **Language agnostic:** Future language bindings (Python, etc.) can use the same FFI
