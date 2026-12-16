# QVariant Implementation — Rust Storage Backend

## 1. Architecture and Ownership

`QVariant` follows the same split used by `QMetaType`:

1. **Value storage and lifetime — Rust** (`crates/qt-core/src/qvariant.rs`)
2. **C ABI boundary — Rust** (`crates/qt-core/src/qvariant_ffi.rs`, `qvar_*` symbols)
3. **Thin C++ Qt-compatible wrapper — C++**
   (`cpp/qtcore/include/QtCore/QVariant.h`, `cpp/qtcore/src/qvariant_compat.cpp`)

`QMetaType` remains the single authoritative source of:

- type IDs
- `sizeof(T)` / `alignof(T)`
- flags
- default/copy/move constructors, destructor and equality callbacks
- registered type names

`QVariant` never creates a second type registry and never implements its own
type erasure. Every construction, copy, move, destruction and equality check
goes through the existing `QMetaType` descriptors and callbacks.

`QVariant` does not reuse the Qt private class layout (`QVariant::Private`).
The C++ wrapper holds one opaque Rust-owned handle (`void *m_handle`); callers
must treat it as a value object with the public Qt 6 subset documented in
`QVARIANT_API_COVERAGE.md`.

## 2. Rust Value Model

```rust
pub struct QVariant {
    type_id: i32,                  // 0 = invalid
    is_null: bool,
    storage: Option<ValueStorage>, // owned heap allocation for valid types
    scratch: Scratch,              // internal zero bytes for invalid constData()
}

struct ValueStorage {
    ptr: NonNull<u8>,
    type_id: i32,
    size: usize,
    alignment: usize,
}
```

### Storage allocation

- Every valid variant owns exactly one heap allocation using
  `std::alloc::Layout::from_size_align(desc.size, desc.alignment)`.
- Size and alignment come from the registered `QMetaType` descriptor, so
  over-aligned types (e.g. `alignas(128)`) are allocated with the required
  alignment.
- Values are constructed in place with the registered constructors.
- `Drop for ValueStorage` invokes the registered destructor (`destruct_at`) and
  then deallocates with the exact same layout.
- Variants are always deep-owned. There is no shared/copy-on-write block, so
  `isDetached()` is always `true` for live variants and `detach()` is a no-op.
- Invalid variants expose a non-null pointer to a `#[repr(align(16))]`
  zero-initialized 24-byte scratch buffer from `constData()`/`data()`, matching
  the non-null-pointer behavior of real Qt. The scratch buffer is not a value
  store for arbitrary types.

### Construction and nullability

`QVariant::from_meta_type(type_id, copy)`:

- returns the invalid variant for type ID `0`, unknown/unregistered types,
  zero-sized types, or types that are not copy-constructible + destructible
  (the same `QVariant` copyability requirement as Qt's
  `isValidMetaTypeForVariant`).
- when `copy` is `None`, additionally requires the type to be
  default-constructible; otherwise the result is invalid.
- constructs the value through `qmetatype::construct_at` (copy callback for
  non-trivial types, bytewise copy only for trivially copy-constructible types,
  default constructor callback for non-trivial default construction).
- sets `is_null = true` when `copy` is `None` (typed-null variant) or for
  `std::nullptr_t`; a non-null `copy` pointer produces a non-null variant even
  if the value is numeric zero.

`QVariant::from_meta_type_move(type_id, src)`:

- requires the type to be copy-constructible, destructible and
  move-constructible. Copyability is required because `QVariant` itself must
  remain copyable even when constructed from an rvalue.
- invokes the registered move constructor callback (or the trivial bytewise
  move path only when the type has no `NeedsMoveConstruction` flag).
- leaves `*src` in a moved-from state; the caller remains responsible for
  destroying `*src`.

### Null state

`is_null()` is true when:

- the variant is invalid (`type_id == 0`), or
- it is a typed null created without a source value, or
- its descriptor has `IsPointer` and the stored pointer value is null.

Numeric zero values are not null. `constData()` does **not** change the null
flag; `data()` / `data_mut()` clears the explicit `is_null` flag (matching Qt's
`QVariant::data()` behavior).

### Clone and clear

- `clone_variant()` performs a deep copy via the type's copy constructor and
  preserves both `type_id` and `is_null`. If copying fails an invalid variant is
  returned.
- `clear()` resets the variant to the invalid state and releases owned storage
  through the registered destructor.

## 3. Equality

`QVariant::equals` mirrors the supported subset of Qt 6 semantics:

1. **Different type IDs:** returns `false` unless both types are numeric built-
   ins (`bool`, integer types `int`/`uint`/`long`/`ulong`/`long long`/
   `unsigned long long`/`short`/`unsigned short`/`char`/`signed char`/
   `unsigned char`/`char16_t`/`char32_t`, and `float`/`double`). Numeric
   comparison uses C++-like integer promotions / floating comparison without
   converting or storing a new variant. Enum and QObject pointer relations are
   not implemented.
2. **Both invalid:** returns `true` (`QVariant() == QVariant()`).
3. **Same valid type:** calls `qmetatype::equals_at`, which:
   - invokes the registered `compare_equality` callback for custom types and
     `QByteArray`;
   - compares pointers for types flagged `IsPointer` when no callback exists;
   - compares built-in scalars directly;
   - returns `None` (and therefore `false`) when the type has no equality
     operation (matching Qt, where `QVariant` of a type without `operator==`
     does not compare equal even to itself).

`operator==` calls `equals`; `operator!=` negates it. `NaN` is not equal to
itself, `-0.0 == 0.0`, and numeric cross-type equality does not depend on the
`is_null` flag.

## 4. Conversion

No converter registry exists yet, so conversion support is intentionally
limited to identity conversion:

- `can_convert(target)` is true only when source and target are the same valid
  registered type ID. Invalid sources, invalid targets and unregistered types
  (such as the `QString` placeholder) return false.
- `convert(target)` succeeds only for same-type registered targets and leaves
  the variant unchanged.
- On failure, the variant is replaced by `QVariant::from_meta_type(target,
  None)`: a valid typed-null target if the target is registered and
  default-constructible, or an invalid variant for unknown/unconstructible
  targets. This matches Qt's failure contract even though cross-type
  conversions (for example `int -> double` or `int -> QString`) are not
  implemented.

## 5. C ABI (`qvar_*`)

All functions are `extern "C"` and panic-safe: every body is wrapped in
`std::panic::catch_unwind` and returns a safe fallback on panic. Handles are
opaque pointers to boxed Rust `QVariant` values.

| Function | Purpose | Ownership / result |
|---|---|---|
| `void *qvar_new(void)` | Create invalid variant | Caller owns handle; release with `qvar_destroy` |
| `void *qvar_from_type(int type_id, const void *copy)` | Copy-construct or typed-null construct | New handle; invalid on failure |
| `void *qvar_from_type_move(int type_id, void *src)` | Move-construct from `*src` | New handle; source remains caller-owned/moved-from |
| `void *qvar_clone(void *handle)` | Deep copy | New handle; output null only on null input/allocation failure |
| `void qvar_destroy(void *handle)` | Destroy handle and contained value | Accepts null |
| `void qvar_clear(void *handle)` | Reset to invalid | Handle remains owned |
| `int qvar_type_id(void *handle)` | Type ID (`0` invalid/null) | Value query |
| `const char *qvar_type_name(void *handle)` | Registered type name pointer | Borrowed from stable Rust cache; null if invalid |
| `int qvar_is_valid(void *handle)` | Validity flag | `0/1` |
| `int qvar_is_null(void *handle)` | Null flag | `0/1` |
| `int qvar_is_detached(void *handle)` | Always `1` for live handles | `0` for null handle |
| `void qvar_detach(void *handle)` | No-op | — |
| `const void *qvar_const_data(void *handle)` | Pointer to const value/scratch | Never null for live handle |
| `void *qvar_data(void *handle)` | Mutable value pointer, clears null flag | Never null for live handle |
| `int qvar_equals(void *lhs, void *rhs)` | Qt equality subset | `1` equal, `0` not equal, `-1` null handle/panic |
| `int qvar_can_convert(void *handle, int target_type_id)` | Identity conversion check | `0/1` |
| `int qvar_convert(void *handle, int target_type_id)` | Identity conversion attempt | `1` success, `0` failure (variant replaced per Qt contract) |

Any null handle passed to a value query returns a safe null/zero/error result;
`qvar_destroy(nullptr)` is safe.

## 6. C++ Compatibility Layer

### Handle management (`qvariant_compat.cpp`)

`QVariant` owns a single `void *m_handle`:

- default constructor creates an invalid variant handle;
- copy constructor deep-clones via `qvar_clone` (falling back to an invalid
  handle if cloning returns null);
- move constructor transfers the handle and leaves the moved-from object with
  a fresh invalid handle so moved-from objects remain safe to query, assign to
  and destroy;
- copy assignment builds a new clone before destroying the old handle and is
  self-assignment safe;
- move assignment destroys the old handle, transfers the source handle and
  gives the source a fresh invalid handle (self-move safe);
- destructor calls `qvar_destroy` only for non-null handles;
- `swap` swaps the opaque handles.

### Constructors and factories (`QVariant.h`)

Implemented:

- `QVariant()` — invalid;
- `explicit QVariant(QMetaType, const void *copy = nullptr)` and
  `fromMetaType(...)`;
- `bool`, `int`, `unsigned int`, `qlonglong`/`long long`,
  `qulonglong`/`unsigned long long`, `double`, `float`;
- `QByteArray` copy and move constructors;
- `fromValue<T>(const T&)` and `fromValue<T>(T&&)`, constrained to
  copy-constructible + destructible types. Supported special cases match Qt:
  - `QMetaType` for `std::nullptr_t` with no copy produces a valid null
    variant of type ID 51;
  - `QVariant` returns a copy/move of the variant itself (no nested variant);
  - `std::monostate` produces an invalid variant;
  - rvalues use move construction when the decayed type is move-constructible
    and the argument is not const; const rvalues are copied;
- static `copyConstruct(QMetaType, const void *)` and
  `moveConstruct(QMetaType, void *)` helpers;
- deprecated `QVariant::Type` enum (core subset) and `explicit QVariant(Type)`;
- deleted pointer constructors template (as in Qt), deleted
  `QVariant(QMetaType::Type)` to avoid silently creating an `int` variant, and
  the `const char *` case rejected through the pointer deletion (QString is
  not available yet).

The `fromValue<T>` SFINAE constraints intentionally match Qt: move-only or
copy-deleted types are rejected at compile time by `fromValue`, and constructing
them through `QMetaType`/`fromMetaType` returns an invalid variant because
variants must be copyable.

### Typed access and templates

- `get_if<T>(QVariant*)` / `get_if<T>(const QVariant*)` check the stored type ID
  and return `nullptr` on mismatch; the pointer-pointee const rule from Qt's
  `canGetTypeFromVariant` is reproduced (`get_if<const T*>` matches a stored
  `T*`).
- `get<T>()` returns `T&`, `const T&`, `T&&` or `const T&&` without a runtime
  type check, matching Qt's precondition-based API.
- `value<T>() const &` and `value<T>() &&` return a copy/move when the exact
  type matches. Because no converter infrastructure exists, a type mismatch
  returns `T{}` instead of performing Qt conversions. `value<QVariant>()`
  returns a copy/move of the variant, as in Qt.
- `canConvert(QMetaType)`, deprecated `canConvert(int)` and `canConvert<T>()`;
- `convert(QMetaType)` and deprecated `convert(int)` (no template `convert<T>()`
  exists in Qt either).
- `setValue<T>(T&&)`, `setValue(const QVariant&)`, `setValue(QVariant&&)`;
- `qvariant_cast<T>` for `const QVariant&` and `QVariant&&`;
- `swap(QVariant&, QVariant&)` ADL free function.

### Exceptions and FFI safety

- Every C++ `QmtTypeOperations` callback is `noexcept`.
- `compareEquality` catches exceptions from a user `operator==` and reports
  `-1`, which maps to “not equal” in Rust.
- Constructor/destructor callbacks are `noexcept`, so a throwing user
  constructor/destructor terminates the process instead of unwinding across the
  Rust FFI boundary.
- Rust registry locks are released before any callback is invoked. Callback
  tables are immutable process-lifetime statics (`createTypeOperations<T>()`).

## 7. QMetaType Integration Details

- `QByteArray` is a built-in type ID `12` whose C++ wrapper is not trivially
  copyable. Its `TypeOperations<QByteArray>` are attached by the static
  initializer in `qmetatype_compat.cpp` via
  `qRegisterMetaType<QByteArray>("QByteArray")`. After registration its flags
  are `NeedsConstruction | NeedsDestruction | NeedsCopyConstruction |
  NeedsMoveConstruction` (`0xC003`) and it has equality comparison callbacks.
- `QMetaType::fromType<T>()` calls `qMetaTypeId<T>()`; for arbitrary C++ types
  the `QMetaTypeId2<T>` fallback lazily registers `TypeOperations<T>` with a
  pretty-function-derived name unless `Q_DECLARE_METATYPE`/`Q_DECLARE_METATYPE_CUSTOM`
  supplied a specialization.
- `TypeOperations<T>` sets flags from type traits and installs callbacks only
  for non-trivial operations; trivial operations use Rust's bytewise
  default/copy/move path. Types with deleted copy/move operations have the
  corresponding `Needs*Construction` flag set without a callback, so capability
  queries correctly report false and `QVariant` refuses to copy them.
- `QString` remains an unregistered placeholder (ID `10`) until a real QString
  implementation exists. Public `QMetaType` queries for it return invalid /
  size 0 / alignment 0 / null name, and QVariant construction returns an invalid
  variant. `QMetaType::fromType<QString>` is intentionally unavailable until
  the type exists.

## 8. Tests

- Rust unit tests in `qvariant.rs` cover invalid variants, typed null, null
  pointer detection, clone independence, `data()` null clearing, equality
  (same/cross-type numeric, NaN, zero) and conversion failure semantics.
- Rust FFI tests in `qvariant_ffi.rs` cover null-handle safety, lifecycle,
  clone independence, conversion and move-construction entry points.
- C++ integration tests in `tests/cpp/qvariant_test.cpp` (20 tests) cover:
  primitives and platform integer/char types, copy/move/assignment/self-
  assignment, `QByteArray`, trivial/non-trivial/over-aligned/no-default/
  move-only/equality-less custom types, lifetime construction/destruction
  counters, deep-copy independence, null semantics, data/detach, numeric
  equality promotion, `get`/`get_if`, `value`, conversions, factories,
  `fromValue` special cases, `swap`/`setValue` and QMetaType metadata, plus
  compile-time `static_assert` checks for deleted constructors and SFINAE
  rejection of move-only types.
- Existing `qmetatype_test` (29 tests) and `qbytearray_test` (20 tests) remain
  green.
- Valgrind Memcheck on `qvariant_test` reports 0 errors and 0 definitely or
  indirectly lost bytes; only process-lifetime registry/descriptor cache
  allocations remain (possibly lost/reachable at exit).

Run:

```sh
cd rust-qt
cargo test --workspace
cmake --build build-qv -j4
./build-qv/qvariant_test
./build-qv/qmetatype_test
./build-qv/qbytearray_test
```

## 9. Known Differences / Deferred Features

- No cross-type converters (`QMetaType::registerConverter` /
  `QMetaType::convert` / `QVariant::convert` beyond identity). There are no
  `toInt()`, `toDouble()`, `toString()`, etc.
- No `QString`, `QChar`, Qt container or GUI type constructors; those modules
  are not implemented in this tree.
- No inline/SBO storage (all values are heap allocated) and no shared-data
  detach machinery (`isDetached()` always true).
- No enum equality/comparison, pointer-relation comparison, `QObject*`
  conversions, `QPartialOrdering compare()`, serialization (`QDataStream`),
  debug stream, iterables or `std::variant` helpers (`fromStdVariant`).
- No in-place `emplace` / `std::in_place_type_t` constructors, `view<T>`, or
  converter/canView APIs.
- No binary or full source compatibility claim; only the documented public
  subset matches Qt 6 semantics.
