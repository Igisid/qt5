# QMetaType API Coverage — Rust Implementation vs Qt 6 Reference

Reference: `qtbase/src/corelib/kernel/qmetatype.h` (Qt 6 dev, dd510b4e)

Legend:
- **Implemented** — full functionality working via Rust backend
- **Partial** — basic structure, limited features
- **Not implemented** — not yet started
- **Depends** — depends on other Qt modules (QObject, QString, etc.)
- **Deferred** — intentionally deferred to later phases

## QMetaType Class — Instance Methods

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| Default constructor | `QMetaType() noexcept` | **Implemented** | Creates invalid type |
| From type ID | `explicit QMetaType(int type)` | **Implemented** | Creates from built-in ID |
| Copy constructor | `QMetaType(const QMetaType&)` | **Implemented** | Default copy |
| Move constructor | `QMetaType(QMetaType&&)` | **Implemented** | Default move |
| Copy assignment | `operator=(const QMetaType&)` | **Implemented** | Default |
| Move assignment | `operator=(QMetaType&&)` | **Implemented** | Default |
| `isValid()` | `bool isValid() const noexcept` | **Implemented** | Type ID non-zero and registered in Rust registry |
| `isRegistered()` | `bool isRegistered() const noexcept` | **Implemented** | Queries Rust registry |
| `registerType()` | `void registerType() const` | **Partial** | No-op: types are registered via `qRegisterMetaType` / lazy `fromType<T>()`; no registration of an arbitrary descriptor is possible |
| `id()` | `int id() const` / `int id(int) const` | **Implemented** | Returns type ID |
| `rawId()` | `int rawId() const` | **Implemented** | Returns raw ID |
| `sizeOf()` | `qsizetype sizeOf() const noexcept` | **Implemented** | Runtime Rust registry query; 0 for unregistered (not `constexpr` here) |
| `alignOf()` | `qsizetype alignOf() const noexcept` | **Implemented** | Runtime Rust registry query; 0 for unregistered (not `constexpr` here) |
| `flags()` | `TypeFlags flags() const noexcept` | **Implemented** | Runtime Rust registry query; `TypeFlags::value` holds the 16-bit flags |
| `typeId()` | `constexpr int typeId() const noexcept` | **Implemented** | Same value as `id()`/`rawId()` |
| Type flag enums / `TypeFlags` | `TypeFlag`, `TypeFlags` | **Partial** | Values and `value`/`testFlag` match Qt bit positions; extra Qt queries not present |
| `metaObject()` | `constexpr const QMetaObject* metaObject() const` | **Not implemented** | Depends on QObject |
| `name()` | `const char* name() const noexcept` | **Implemented** | Returns stable name pointer; `nullptr` for invalid/unregistered |
| `create()` | `void* create(const void* copy = nullptr) const` | **Implemented** | Allocates + constructs |
| `destroy()` | `void destroy(void* data) const` | **Implemented** | Destructs + deallocates |
| `construct()` | `void* construct(void* where, const void* copy = nullptr) const` | **Implemented** | Placement construction via Rust-validated layout/callbacks |
| `destruct()` | `void destruct(void* data) const` | **Implemented** | Invokes registered destructor; no-op for trivially destructible types |
| `compare()` | `QPartialOrdering compare(const void* lhs, const void* rhs) const` | **Not implemented** | Ordering API and `isOrdered()` not available |
| `equals()` | `bool equals(const void* lhs, const void* rhs) const` | **Implemented** | Uses `compare_equality` callback when registered, else pointer/built-in scalar comparison |
| `isDefaultConstructible()` | `bool isDefaultConstructible() const noexcept` | **Implemented** | Checks flags |
| `isCopyConstructible()` | `bool isCopyConstructible() const noexcept` | **Implemented** | Checks flags |
| `isMoveConstructible()` | `bool isMoveConstructible() const noexcept` | **Implemented** | Checks flags |
| `isDestructible()` | `bool isDestructible() const noexcept` | **Implemented** | Checks size > 0 |
| `isEqualityComparable()` | `bool isEqualityComparable() const` | **Implemented** | True when a compare callback exists or type is a known built-in scalar/pointer |
| `isOrdered()` | `bool isOrdered() const` | **Not implemented** | Requires lessThan |
| `save()` / `load()` | `bool save(QDataStream&, const void*) const` | **Not implemented** | Requires QDataStream |
| `underlyingType()` | `QMetaType underlyingType() const` | **Not implemented** | Typedef support |
| `debugStream()` | `bool debugStream(QDebug& dbg, const void* rhs)` | **Not implemented** | Requires QDebug |

## QMetaType Class — Static Methods

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| `registerNormalizedTypedef()` | `static void registerNormalizedTypedef(...)` | **Not implemented** | Typedef support |
| `isRegistered()` | `static bool isRegistered(int type)` | **Implemented** | Queries Rust registry |
| `fromType<T>()` | `template<typename T> static QMetaType fromType()` | **Implemented** | Built-ins resolve to fixed IDs; arbitrary C++ types register lazily with `TypeOperations<T>` callbacks |
| `fromName()` | `static QMetaType fromName(const char*)` | **Implemented** | Registered-name lookup; `const char*` subset (no `QByteArrayView` yet) |
| `registerConverter<From,To>()` | Various template overloads | **Not implemented** | Type conversion |
| `registerMutableView<From,To>()` | Various template overloads | **Not implemented** | Mutable view |
| `convert()` | `static bool convert(QMetaType, ...)` | **Not implemented** | Type conversion |
| `canConvert()` | `static bool canConvert(QMetaType, QMetaType)` | **Not implemented** | Check conversion |
| `view()` | `static bool view(QMetaType, ...)` | **Not implemented** | Mutable view |
| `canView()` | `static bool canView(QMetaType, QMetaType)` | **Not implemented** | Check view |
| `hasRegisteredConverterFunction()` | `static bool hasRegisteredConverterFunction(...)` | **Not implemented** | Converter registry |
| `hasRegisteredMutableViewFunction()` | `static bool hasRegisteredMutableViewFunction(...)` | **Not implemented** | Mutable view registry |
| `registerConverterFunction()` | `static bool registerConverterFunction(...)` | **Not implemented** | Register converter |
| `unregisterConverterFunction()` | `static void unregisterConverterFunction(...)` | **Not implemented** | Unregister converter |
| `registerMutableViewFunction()` | `static bool registerMutableViewFunction(...)` | **Not implemented** | Register mutable view |
| `unregisterMutableViewFunction()` | `static void unregisterMutableViewFunction(...)` | **Not implemented** | Unregister mutable view |

## Q_DECLARE_METATYPE Macro

| Aspect | Status | Notes |
|--------|--------|-------|
| Macro definition | **Implemented** | `Q_DECLARE_METATYPE` forwards to `Q_DECLARE_METATYPE_CUSTOM`, which specializes `QMetaTypeId<T>` |
| Lazy registration | **Implemented** | `qt_metatype_id()` calls `qRegisterMetaTypeImpl<T>(#T)` once via function-local static |
| Thread safety | **Implemented** | C++ function-local static + Rust registry mutex |
| Automatic registration | **Implemented** | `QMetaTypeId2<T>` fallback lazily registers arbitrary types without explicit macro |
| Name resolution | **Partial** | Macro uses `#TYPE`; automatic registration uses pretty-function-derived names (fallback `typeid(T).name()`) |

## qMetaTypeId<T>()

| Aspect | Status | Notes |
|--------|--------|-------|
| Built-in types | **Implemented** | Compile-time constant IDs (`QMetaTypeId2` specializations) |
| Custom types | **Implemented** | Explicit macro specialization or lazy automatic registration |
| QMetaType reference handling | **Implemented** | Decay/`const T&` forwarding; references rejected for registration |

## qRegisterMetaType<T>()

| Aspect | Status | Notes |
|--------|--------|-------|
| Template specialization | **Implemented** | Creates `TypeOperations<T>` callbacks and flags |
| Name override | **Implemented** | Optional name parameter |
| Idempotent | **Implemented** | Re-registering an existing name updates operations/metadata and returns same ID |
| Built-in / placeholder activation | **Implemented** | Built-ins return fixed IDs; `QByteArray` (ID 12) attaches its non-trivial operations via static initializer |
| Validation | **Implemented** | Rejects empty names, null ops, zero/non-power-of-two alignment/size overflow |

## Summary

| Category | Implemented | Partial | Not Implemented |
|----------|------------|---------|-----------------|
| Instance methods | 25 | 2 | 6 |
| Static methods | 3 | 0 | 13 |
| `Q_DECLARE_METATYPE` / `qMetaTypeId` / `qRegisterMetaType` | 12 | 1 | 0 |
| **Total** | **40** | **3** | **19** |

## QVariant Integration

`QVariant` is built directly on this `QMetaType` registry; see
`QVARIANT_API_COVERAGE.md` and `QVARIANT_IMPLEMENTATION.md`. Its Rust value
storage uses the same descriptors and callbacks for construction, copy, move,
destruction and equality. `QByteArray` (ID 12) gets its non-trivial operations
registered by the static initializer in `qmetatype_compat.cpp`. Placeholder
types without an implementation (currently `QString`) remain unregistered and
publicly invalid.

## Deferred Features (intentionally out of scope)

1. **Type conversion** — `registerConverter`, `convert`, `canConvert`
2. **Mutable view** — `registerMutableView`, `view`, `canView`
3. **DataStream** — `save`, `load`, `hasRegisteredDataStreamOperators`
4. **Debug stream** — `debugStream`, `hasRegisteredDebugStreamOperator`
5. **QMetaObject integration** — `metaObject()` for gadgets/enums
6. **Typedef support** — `registerNormalizedTypedef`, `underlyingType`
7. **Iterable/association** — QMetaSequence, QMetaAssociation integration
8. **QObject conversion** — qobject_cast-based conversions
9. **Enum conversion** — QMetaEnum-based conversions

## Dependencies

- **Implemented independently:** Type registry, built-in types, basic operations
- **Depends on QString:** QString built-in type registration
- **Depends on QObject:** metaObject(), PointerToQObject flags, qobject_cast
- **Depends on QDataStream:** save/load operations
- **Depends on QDebug:** debugStream operations
