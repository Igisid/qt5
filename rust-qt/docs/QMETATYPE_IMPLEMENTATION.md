# QMetaType Implementation — Rust Backend

This document describes the current Rust-backed `QMetaType` and `QVariant`
integration. See `QVARIANT_IMPLEMENTATION.md` for the QVariant value-storage
layer built on top of it.

## 1. Registry Architecture

### Overview

The QMetaType system is implemented as a Rust-owned type registry with C++
template adapters supplying type-specific operations. The architecture
separates:

1. **Type metadata** — owned by Rust (`TypeDescriptor`)
2. **Type operations** — owned by C++ templates (`TypeOperations<T>`)
3. **Registry state** — global `OnceLock<Mutex<TypeRegistry>>` in Rust

`QMetaType` is the single authoritative registry: type IDs, sizes, alignments,
flags, names, capability queries and construct/copy/move/destroy/equality
callbacks all come from it. `QVariant` does not maintain a second registry or
its own type-erasure scheme.

### TypeRegistry Structure

```
TypeRegistry
├── builtins: HashMap<i32, TypeDescriptor>       // Built-in descriptors + unregistered placeholders
├── custom_types: HashMap<i32, TypeDescriptor>   // User-registered custom types
├── custom_operations: HashMap<i32, TypeOperationsHandle> // C++ callback table pointers
├── next_user_id: i32                            // Next ID for custom types (starts at 65536)
└── name_to_id: HashMap<String, i32>             // Registered name -> type ID lookup
```

A descriptor may exist as an internal placeholder (`is_registered == false`,
e.g. `QString`). Public queries use `TypeRegistry::get_registered()`, so such
placeholders report invalid/zero/`nullptr` through the C ABI until a real
implementation attaches operations and activates them.

### Thread Safety

- **Global initialization:** lazily initialized via `OnceLock`; explicit
  `qmt_init_registry()` is kept for compatibility and idempotent.
- **Registry access:** `Mutex<TypeRegistry>`; poisoned locks are recovered with
  `into_inner()` to keep FFI entry points panic-safe.
- **No cross-boundary locks:** lookup helpers clone the descriptor and copy the
  operations handle while holding the lock, release it, and only then invoke
  C++ callbacks.
- **Stable C pointers:** `CachedDescriptor` boxes descriptors and `CString`
  names; old versions are retained so pointers returned to C++ remain valid,
  and an entry is replaced only when metadata changes.
- **Immutable callback tables:** `createTypeOperations<T>()` stores a static
  `QmtTypeOperations` per C++ type.

## 2. TypeDescriptor

Each registered type has a `TypeDescriptor` containing:

```rust
pub struct TypeDescriptor {
    pub type_id: i32,          // Unique identifier (built-in or 65536+)
    pub name: String,          // Canonical type name
    pub size: usize,           // sizeof(T)
    pub alignment: usize,      // alignof(T)
    pub flags: TypeFlags,      // Capability bit flags
    pub is_registered: bool,   // Whether publicly active in the registry
}
```

### TypeFlags

`TypeFlags` is a `u16` bitflags type with `Copy`, `Clone`, `PartialEq`, `Eq`,
matching Qt 6 flag positions:

```rust
bitflags! {
    pub struct TypeFlags: u16 {
        const NEEDS_CONSTRUCTION        = 0x0001; // Non-trivial default ctor
        const NEEDS_DESTRUCTION         = 0x0002; // Non-trivial dtor
        const RELOCATABLE_TYPE          = 0x0004; // Trivially copyable / memcpy-safe
        const POINTER_TO_QOBJECT        = 0x0008;
        const IS_ENUMERATION            = 0x0010;
        const SHARED_POINTER_TO_QOBJECT = 0x0020;
        const WEAK_POINTER_TO_QOBJECT   = 0x0040;
        const TRACKING_POINTER_TO_QOBJECT = 0x0080;
        const IS_UNSIGNED_ENUMERATION   = 0x0100;
        const IS_GADGET                 = 0x0200;
        const POINTER_TO_GADGET         = 0x0400;
        const IS_POINTER                = 0x0800;
        const IS_QML_LIST               = 0x1000;
        const IS_CONST                  = 0x2000;
        const NEEDS_COPY_CONSTRUCTION   = 0x4000; // Non-trivial copy ctor (Qt 6.5+)
        const NEEDS_MOVE_CONSTRUCTION   = 0x8000; // Non-trivial move ctor (Qt 6.5+)
    }
}
```

## 3. Registration

### Built-in Types

Built-in descriptors are created at registry initialization with fixed Qt 6
IDs. Scalar sizes/alignments come from platform C types (`c_int`, `c_long`,
`c_longlong`, etc.). `char` (ID 34) is intentionally a 1-byte, alignment-1
`RelocatableType`, not Rust's Unicode `char`.

| ID | Name | Size / alignment | Status |
|----|------|------------------|--------|
| 0 | `unknown` | 0 / 0 | Unregistered placeholder |
| 1 | `bool` | `sizeof(bool)` | Registered scalar |
| 2 | `int` | `sizeof(c_int)` | Registered scalar |
| 3 | `uint` | `sizeof(c_uint)` | Registered scalar |
| 4 | `long long` | `sizeof(c_longlong)` | Registered scalar |
| 5 | `unsigned long long` | `sizeof(c_ulonglong)` | Registered scalar |
| 6 | `double` | `sizeof(f64)` | Registered scalar |
| 10 | `QString` | 24 / 8 (placeholder) | **Unregistered placeholder** until a real QString exists |
| 12 | `QByteArray` | `sizeof(QByteArray)` / align | Built-in ID activated by `qRegisterMetaType<QByteArray>("QByteArray")` |
| 31 | `void *` | pointer size / alignment | Registered, `RELOCATABLE_TYPE | IS_POINTER` |
| 32 | `long` | `sizeof(c_long)` | Registered scalar |
| 33 | `short` | `sizeof(c_short)` | Registered scalar |
| 34 | `char` | 1 / 1 | Registered scalar |
| 35 | `unsigned long` | `sizeof(c_ulong)` | Registered scalar |
| 36 | `unsigned short` | `sizeof(c_ushort)` | Registered scalar |
| 37 | `unsigned char` | `sizeof(c_uchar)` | Registered scalar |
| 38 | `float` | `sizeof(f32)` | Registered scalar |
| 40 | `signed char` | `sizeof(c_schar)` | Registered scalar |
| 43 | `void` | 0 / 1 | Unregistered placeholder |
| 51 | `std::nullptr_t` | pointer size / alignment | Registered scalar-like type (all-zero representation) |
| 56 | `char16_t` | 2 / 2 | Registered scalar |
| 57 | `char32_t` | 4 / 4 | Registered scalar |

Other fixed Qt IDs (containers, GUI/widgets types, `QObject*`, etc.) are
reserved in the `QMetaType::Type` enum but have no registered operations until
their modules exist.

### Custom Types

Custom types reach the `QMetaType` registry through the existing C++ template
layer:

- For a type with `Q_DECLARE_METATYPE(T)` or
  `Q_DECLARE_METATYPE_CUSTOM(T)`, the macro specializes `QMetaTypeId<T>` with
  `Defined = 1`; `qt_metatype_id()` calls
  `QtPrivate::qRegisterMetaTypeImpl<T>(#T)` with the stringified name.
- For arbitrary types without an explicit declaration, `QMetaTypeId2<T>` falls
  back to lazy automatic registration using a pretty-function-derived name.
- Built-in types have direct `QMetaTypeId2` specializations returning their
  fixed IDs without touching the registry. `QByteArray` has a built-in
  specialization whose `qt_metatype_id()` calls
  `qRegisterMetaTypeImpl<QByteArray>("QByteArray")` so its non-trivial C++
  wrapper operations are attached to ID 12.
- `TypeOperations<T>` derives capability flags from C++ type traits and
  installs callbacks only for non-trivial operations. Trivial operations use
  Rust's bytewise zero-init/copy fallback. Deleted copy/move constructors set
  the corresponding `NEEDS_*` flag without installing a callback, so capability
  queries correctly return false.
- `qmt_register_type` validates: non-empty name, non-null operations, power-of-
  two alignment, and non-zero size (validated again in
  `TypeRegistry::register_custom_type` with `size <= isize::MAX`). Registering
  an existing name updates the descriptor and operations; registering the name
  of an unregistered built-in placeholder (such as `QString` in future, or
  `QByteArray` today) activates that fixed ID instead of allocating a new one.

Registration returns the type ID (or 0 on failure) and is idempotent by name.
`qmt_unregister_type` only removes user-defined IDs (`>= User`), never built-in
IDs.

## 4. Built-in Type IDs

IDs `0..63` are reserved for core types, `0x1000..0x1017` for GUI types, and
`0x2000` for `QSizePolicy`; user-defined IDs start at `QMetaType::User`
(65536). IDs match Qt 6 for all supported types.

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

`QmtTypeOperations` matches the Rust `#[repr(C)]` mirror. Callback tables are
provided by `createTypeOperations<T>()` and stay alive for the process
lifetime.

### Exception Safety

- All callbacks are declared `noexcept`; an exception escaping a user
  constructor, move constructor or destructor calls `std::terminate` and can
  never unwind across the Rust FFI boundary.
- `TypeOperations<T>::compareEquality` wraps the user `operator==` in
  `try/catch (...)`. On an exception it writes `-1` into the result
  out-parameter, which Rust treats as "comparison unavailable" (`false` for
  equality) rather than propagating.
- Every `extern "C"` Rust entry point wraps its body in
  `std::panic::catch_unwind` and returns a safe fallback on panic.

## 6. C ABI Function Inventory (`qmt_*`)

All functions are `extern "C"` and panic-safe.

| Function | Purpose | Returns |
|----------|---------|---------|
| `qmt_init_registry()` | Ensure global registry exists | void |
| `qmt_descriptor(type_id)` | Get cached type metadata | `const QmtDescriptor*` or NULL |
| `qmt_type_name(type_id)` | Get stable type name | `const char*` or NULL |
| `qmt_size_of(type_id)` | Get type size | `size_t` (0 if unregistered) |
| `qmt_align_of(type_id)` | Get type alignment | `size_t` (0 if unregistered) |
| `qmt_type_flags(type_id)` | Get type flags | `uint` |
| `qmt_is_registered(type_id)` | Check if registered | `int` (0/1) |
| `qmt_from_name(name)` | Find registered type by name | `int` type ID or 0 |
| `qmt_register_type(name, ops)` | Register/activate custom type | `int` type ID or 0 |
| `qmt_unregister_type(type_id)` | Unregister custom type | `int` (0/1) |
| `qmt_get_type_operations(type_id)` | Get operations table pointer | `const void*` or NULL |
| `qmt_create(type_id, copy)` | Allocate + construct | `void*` or NULL |
| `qmt_destroy(type_id, data)` | Destruct + deallocate | void |
| `qmt_construct(where, type_id, copy)` | Placement construct | `where` or NULL |
| `qmt_destruct(type_id, data)` | In-place destruction | void |
| `qmt_copy(type_id, dst, src)` | Copy-construct into uninitialized `dst` | `int` (0 success, -1 failure) |
| `qmt_move(type_id, dst, src)` | Move-construct into uninitialized `dst` | `int` (0 success, -1 failure) |
| `qmt_equals(type_id, lhs, rhs)` | Compare two live values | `int` (1 equal, 0 unequal, -1 unavailable) |
| `qmt_is_default_constructible(id)` | Capability query | `int` (0/1) |
| `qmt_is_copy_constructible(id)` | Capability query | `int` (0/1) |
| `qmt_is_move_constructible(id)` | Capability query | `int` (0/1) |
| `qmt_is_destructible(id)` | Capability query | `int` (0/1) |
| `qmt_is_equality_comparable(id)` | Capability query | `int` (0/1) |
| `qmt_custom_type_count()` | Count user custom types | `int` |
| `qmt_next_user_id()` | Next available user ID | `int` |

## 7. Memory Ownership Model

### Allocation

| Operation | Allocator | Free |
|-----------|-----------|------|
| `qmt_create()` / `QMetaType::create()` | Rust `std::alloc::alloc` with `Layout::from_size_align(desc.size, desc.alignment.max(1))` | `qmt_destroy()` / `QMetaType::destroy()` destructs then deallocates with the same layout |
| `qmt_construct()` / `QMetaType::construct()` | Caller-provided storage (alignment checked against descriptor) | Caller manages, using `destruct()` for non-trivial types |

### Construction

- **Default construction:** invokes the registered `default_constructor`
  callback when present; otherwise rejects types flagged `NEEDS_CONSTRUCTION`;
  otherwise zero-initializes the exact descriptor size.
- **Copy construction:** invokes `copy_constructor` when present; otherwise
  rejects types flagged `NEEDS_COPY_CONSTRUCTION`; otherwise copies bytes only
  for trivial-copy types.
- **Move construction:** invokes `move_constructor` when present; otherwise
  rejects types flagged `NEEDS_MOVE_CONSTRUCTION`; otherwise copies bytes.
  The source is left in a moved-from state and remains the caller's
  responsibility to destroy.
- **Destruction:** invokes `destructor` when present; trivial types need no
  callback.
- **Equality:** uses `compare_equality` when present; otherwise compares
  `IS_POINTER` values, or compares built-in scalars directly; otherwise reports
  equality unavailable.

### Alignment

Allocations and construction use the exact descriptor alignment (validated as a
power of two), so over-aligned types (e.g. `alignas(128)`) are handled without
shrinking alignment. `QByteArray` is a non-trivially-copyable built-in whose
`void*`-sized C++ wrapper stores an opaque Rust handle.

## 8. Type Flags

Flags are derived from C++ type traits in `TypeOperations<T>`:

| Flag | Derived From | Meaning |
|------|--------------|---------|
| NEEDS_CONSTRUCTION | `!is_trivially_default_constructible_v<T>` | Non-trivial default ctor (callback or unavailable) |
| NEEDS_DESTRUCTION | `!is_trivially_destructible_v<T>` | Non-trivial dtor |
| NEEDS_COPY_CONSTRUCTION | `!is_trivially_copy_constructible_v<T>` | Non-trivial copy ctor |
| NEEDS_MOVE_CONSTRUCTION | `!is_trivially_move_constructible_v<T>` | Non-trivial move ctor |
| RELOCATABLE_TYPE | `is_trivially_copyable_v<T>` | Safely copyable/relocatable with memcpy |
| IS_POINTER | `is_pointer_v<T>` | Pointer type |
| IS_ENUMERATION | `is_enum_v<T>` | Enumeration |
| IS_UNSIGNED_ENUMERATION | enum with unsigned underlying type | Unsigned enumeration |

For built-in types, flags are set explicitly based on known properties (for
example scalars are `RELOCATABLE_TYPE`; `void *` adds `IS_POINTER`; all
`QByteArray` capability flags are set and it is not relocatable, giving
`0xC003`). `QMetaType::flags()` exposes the 16-bit value through the wrapper's
`TypeFlags` struct.

## 9. Concurrency

- **Registry:** protected by a poison-safe `Mutex<TypeRegistry>`.
- **C++ operations:** static `QmtTypeOperations` structs are immutable after
  initialization (Meyers singleton).
- **Type lookups:** snapshot metadata and release the registry lock before any
  construction/destruction/equality callback runs.
- **Registration:** serialized through the mutex; descriptor cache updates are
  serialized through its own mutex.
- **FFI:** all entry points catch panics; no Rust panic crosses the ABI.

## 10. Known Differences from Qt 6

1. **No converter/view registry** — `QMetaType::registerConverter`,
   `QMetaType::convert`, `QMetaType::canConvert`, mutable views and
   `QMetaType::view` are not implemented.
2. **Limited comparison API** — `QMetaType::equals` works through callbacks and
   built-in scalar/pointer comparison; `QMetaType::compare` (ordering /
   `QPartialOrdering`) and `isOrdered()` are not implemented.
3. **No QMetaObject integration** — `metaObject()`, gadget/enum metadata,
   iterable/association (`QMetaSequence`/`QMetaAssociation`) APIs are not
   implemented. Enum flag derivation exists, but enum conversion/comparison
   integration is not.
4. **No serialization/debug stream** — `save()`, `load()`, `debugStream()`,
   `hasRegisteredDataStreamOperators()` and related hooks are not implemented.
5. **Limited type names** — explicit macro declarations use the stringified
   type name; automatic registration derives a name from compiler pretty
   functions (with `typeid(T).name()` fallback). Qt's full normalized/demangled
   naming rules are not reproduced.
6. **Placeholder types** — `QString` and other types without implementations
   stay unregistered; public queries report invalid/0/`nullptr`. `QMetaType`
   header metadata methods are runtime FFI queries, not `constexpr` as in Qt.

### Matching Behavior

- Type IDs match Qt 6 for supported built-in types.
- Size/alignment match the compilation platform (including `char` = 1 byte).
- User type IDs start at 65536.
- Flag bit positions match Qt 6.
- Public `isValid()` / `name()` / metadata behavior for unregistered types
  matches Qt's invalid-metatype semantics.

## 11. QVariant Integration

`QVariant` is implemented on top of this registry (details in
`QVARIANT_IMPLEMENTATION.md`):

1. **Storage:** each valid variant owns one heap allocation sized/aligned from
   the authoritative `QMetaType` descriptor (no second type registry or type
   erasure). Invalid variants expose internal scratch storage for non-null
   `constData()`/`data()`.
2. **Construction/copy/move/destroy:** `QVariant` calls the same Rust helpers
   (`construct_at`, `move_construct_at`, `destruct_at`, capability queries,
   `equals_at`) used by `qmt_*`, so C++ user types with non-trivial or
   over-aligned operations work via the callbacks registered in `QMetaType`.
3. **Capabilities:** `QVariant` requires registered types with non-zero size
   that are copy-constructible and destructible; default construction requires
   default constructibility; move construction additionally requires move
   constructibility. Move-only types are rejected as Qt requires variants to
   be copyable.
4. **Equality:** delegates same-type comparison to `equals_at` and implements
   numeric cross-type comparison for built-in numeric types.
5. **Conversion:** no QMetaType converter registry exists yet, so only
   identity conversion is supported; failure replaces the variant with a
   typed-null target (or invalid) as in Qt.

## 12. Architectural Decisions

### Why Rust owns the registry

- **Type safety:** ownership/layout logic lives in one place; registry entries
  are protected by Rust's RAII and borrow checking.
- **Memory safety:** construction/destruction helpers validate sizes,
  alignments and capability flags before touching memory.
- **Concurrency:** `Mutex` + `OnceLock` provide thread safety and lazy
  initialization; lock ordering keeps callbacks outside the lock.
- **Panic safety:** `catch_unwind` at the C ABI prevents unwinding into C++.

### Why C++ provides operations

- **Template adaptation:** C++ templates generate operations for any user type.
- **Placement new / destructors:** C++ knows how to construct and destroy
  arbitrary types at caller-provided addresses.
- **Standard traits:** `is_trivially_copyable`, `is_copy_constructible`, etc.
  drive flags and callback installation.

### Why C ABI boundary

- **Stable interface:** C ABI types/function pointers are simple and
  universally accessible (and future bindings can reuse them).
- **Debugging:** C-compatible structs can be inspected in GDB/LLDB.
- **No exceptions across FFI:** callbacks are `noexcept` and Rust entry points
  catch panics, giving a hard safety boundary.
