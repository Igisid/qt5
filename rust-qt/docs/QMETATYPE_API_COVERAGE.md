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
| `isValid()` | `bool isValid() const noexcept` | **Implemented** | Checks type ID |
| `isRegistered()` | `bool isRegistered() const noexcept` | **Implemented** | Queries Rust registry |
| `registerType()` | `void registerType() const` | **Partial** | No-op for built-ins |
| `id()` | `int id(int = 0) const` | **Implemented** | Returns type ID |
| `rawId()` | `int rawId() const` | **Implemented** | Returns raw ID |
| `sizeOf()` | `constexpr qsizetype sizeOf() const` | **Implemented** | Queries Rust registry |
| `alignOf()` | `constexpr qsizetype alignOf() const` | **Implemented** | Queries Rust registry |
| `flags()` | `constexpr TypeFlags flags() const` | **Implemented** | Queries Rust registry |
| `metaObject()` | `constexpr const QMetaObject* metaObject() const` | **Not implemented** | Depends on QObject |
| `name()` | `constexpr const char* name() const` | **Implemented** | Returns type name |
| `create()` | `void* create(const void* copy = nullptr) const` | **Implemented** | Allocates + constructs |
| `destroy()` | `void destroy(void* data) const` | **Implemented** | Destructs + deallocates |
| `construct()` | `void* construct(void* where, const void* copy = nullptr) const` | **Implemented** | Placement new |
| `destruct()` | `void destruct(void* data) const` | **Partial** | No-op for trivial types |
| `compare()` | `QPartialOrdering compare(const void* lhs, const void* rhs) const` | **Partial** | Simple byte comparison |
| `equals()` | `bool equals(const void* lhs, const void* rhs) const` | **Implemented** | Byte comparison |
| `isDefaultConstructible()` | `bool isDefaultConstructible() const noexcept` | **Implemented** | Checks flags |
| `isCopyConstructible()` | `bool isCopyConstructible() const noexcept` | **Implemented** | Checks flags |
| `isMoveConstructible()` | `bool isMoveConstructible() const noexcept` | **Implemented** | Checks flags |
| `isDestructible()` | `bool isDestructible() const noexcept` | **Implemented** | Checks size > 0 |
| `isEqualityComparable()` | `bool isEqualityComparable() const` | **Implemented** | Built-in types only |
| `isOrdered()` | `bool isOrdered() const` | **Not implemented** | Requires lessThan |
| `save()` / `load()` | `bool save(QDataStream&, const void*) const` | **Not implemented** | Requires QDataStream |
| `underlyingType()` | `QMetaType underlyingType() const` | **Not implemented** | Typedef support |
| `debugStream()` | `bool debugStream(QDebug& dbg, const void* rhs)` | **Not implemented** | Requires QDebug |

## QMetaType Class — Static Methods

| Method | Signature | Status | Notes |
|--------|-----------|--------|-------|
| `registerNormalizedTypedef()` | `static void registerNormalizedTypedef(...)` | **Not implemented** | Typedef support |
| `isRegistered()` | `static bool isRegistered(int type)` | **Implemented** | Queries Rust registry |
| `fromType<T>()` | `template<typename T> static QMetaType fromType()` | **Implemented** | Compile-time for built-ins |
| `fromName()` | `static QMetaType fromName(QByteArrayView)` | **Implemented** | Name lookup |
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
| Macro definition | **Implemented** | Via Q_DECLARE_METATYPE_CUSTOM |
| Lazy registration | **Implemented** | Uses Meyer's singleton pattern |
| Thread safety | **Implemented** | Static local variable |
| Name resolution | **Partial** | Uses macro stringification |

## qMetaTypeId<T>()

| Aspect | Status | Notes |
|--------|--------|-------|
| Built-in types | **Implemented** | Compile-time constants |
| Custom types | **Implemented** | Runtime registration |

## qRegisterMetaType<T>()

| Aspect | Status | Notes |
|--------|--------|-------|
| Template specialization | **Implemented** | Creates TypeOperations<T> |
| Name override | **Implemented** | Optional name parameter |
| Idempotent | **Implemented** | Returns same ID on re-register |

## Summary

| Category | Implemented | Partial | Not Implemented |
|----------|------------|---------|-----------------|
| Instance methods | 22/30 | 2/30 | 6/30 |
| Static methods | 3/16 | 0/16 | 13/16 |
| Macros | 2/2 | — | — |
| **Total** | **27/48** | **2/48** | **19/48** |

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
