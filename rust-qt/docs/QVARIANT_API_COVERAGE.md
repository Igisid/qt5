# QVariant API Coverage — Rust Implementation vs Qt 6 Reference

Reference: `qtbase/src/corelib/kernel/qvariant.h` and
`qtbase/src/corelib/kernel/qvariant.cpp` (Qt 6 dev, dd510b4e; behavior checked
against Qt 6.12.1 where noted).

Legend:
- **Implemented** — supported by the Rust storage backend and C++ wrapper,
  with Qt-compatible behavior for the documented subset
- **Partial** — available with intentionally limited semantics
- **Not implemented** — not exposed yet
- **Depends** — requires another Qt module/type that has no real
  implementation in this tree yet
- **Deferred** — intentionally out of scope for the current phase

## Constructors and Destructor

| API | Status | Notes |
|-----|--------|-------|
| `QVariant() noexcept` | **Implemented** | Invalid variant: type ID 0, `isNull() == true`, non-null `constData()` scratch |
| `~QVariant()` | **Implemented** | Releases the opaque Rust handle (runs the registered destructor) |
| `explicit QVariant(QMetaType type, const void *copy = nullptr)` | **Implemented** | Copies `*copy` when non-null; typed-null default construction when null. Produces invalid variant for unknown/unregistered types, zero-size types or unsupported capabilities |
| `QVariant(const QVariant &)` | **Implemented** | Deep copy through `QMetaType` copy callback; independent storage |
| `QVariant(QVariant &&) noexcept` | **Implemented** | Transfers Rust handle; moved-from object is left as a valid invalid variant |
| `QVariant(bool) noexcept` | **Implemented** | Type ID `QMetaType::Bool` |
| `QVariant(int) noexcept` | **Implemented** | Type ID `QMetaType::Int` |
| `QVariant(unsigned int) noexcept` | **Implemented** | Type ID `QMetaType::UInt` |
| `QVariant(qlonglong) noexcept` | **Implemented** | Type ID `QMetaType::LongLong` |
| `QVariant(qulonglong) noexcept` | **Implemented** | Type ID `QMetaType::ULongLong` |
| `QVariant(double) noexcept` | **Implemented** | Type ID `QMetaType::Double` |
| `QVariant(float) noexcept` | **Implemented** | Type ID `QMetaType::Float` |
| `QVariant(const QByteArray &) noexcept` | **Implemented** | Deep copy; type ID `QMetaType::QByteArray` |
| `QVariant(QByteArray &&) noexcept` | **Implemented** | Moves from source; source wrapper retains its moved-from state |
| `QVariant(const char *)` | **Depends** | Rejected by the deleted pointer template; needs `QString` |
| `QVariant(const volatile void *) = delete` | **Implemented** | Rejected through the deleted pointer constructor template |
| Pointer constructors (`void *`, `T *`, member pointers) | **Implemented** | Deleted template matches Qt's implicit-pointer-to-`bool` protection |
| `QVariant(QMetaType::Type) = delete` | **Implemented** | Prevents `QVariant(QMetaType::Int)` from becoming an `int` variant |
| `explicit QVariant(Type)` (deprecated) | **Implemented** | Thin wrapper over `QVariant(QMetaType)`; `QVariant::Type` enum itself is **Partial** (core/Qt6 common subset, missing widget/model entries) |
| Other Qt value constructors (`QChar`, `QDate`, `QTime`, `QDateTime`, `QBitArray`, `QString`, `QStringList`, `QList`, `QMap`, `QHash`, `QJson*`, `QLocale`, `QUrl`, `QSize*`, `QPoint*`, `QLine*`, `QRect*`, `QEasingCurve`, `QRegularExpression`, `QModelIndex`, `QUuid`, ...) | **Depends** | Those value types are not implemented in this tree |
| `QVariant(std::in_place_type_t<T>, Args&&...)` / initializer-list overloads | **Deferred** | No `emplace`/in-place infrastructure yet |
| `QVariant::Reference<T>` / `QVariant::ConstReference<T>` | **Deferred** | No reference/view support |
| `DataPtr` / `data_ptr()` | **Not implemented** | Internal layout is opaque Rust storage, not `QVariant::Private` |

## Assignment and Swap

| API | Status | Notes |
|-----|--------|-------|
| `operator=(const QVariant &)` | **Implemented** | Deep copy; self-assignment safe; strong handling of allocation failure |
| `operator=(QVariant &&) noexcept` | **Implemented** | Destroys old storage, transfers handle; self-move safe; moved-from gets a fresh invalid handle |
| `void swap(QVariant &) noexcept` | **Implemented** | Swaps opaque handles |
| `swap(QVariant &, QVariant &) noexcept` | **Implemented** | Free function calling member `swap` |

## Type Information and State

| API | Status | Notes |
|-----|--------|-------|
| `int userType() const` | **Implemented** | Alias of `typeId()` |
| `int typeId() const` | **Implemented** | Returns 0 for invalid |
| `const char *typeName() const` | **Implemented** | Borrowed stable Rust name pointer; `nullptr` for invalid/unregistered |
| `QMetaType metaType() const` | **Implemented** | Returns `QMetaType(typeId())`; authoritative metadata lives in Rust `QMetaType` registry |
| `bool isValid() const` | **Implemented** | True only for a valid registered type |
| `bool isNull() const` | **Implemented** | True for invalid, typed null, `std::nullptr_t`, or stored null pointer; numeric zero is **not** null |
| `void clear()` | **Implemented** | Destroys contained value and resets to invalid |
| `void detach()` | **Implemented** | No-op: variants are always deeply owned |
| `bool isDetached() const` | **Implemented** | Always `true` for live variants |
| `void *data()` | **Implemented** | Non-null; clears the explicit null flag on write access |
| `const void *constData() const` | **Implemented** | Non-null even for invalid/typed-null variants (scratch storage for invalid) |
| `const void *data() const` | **Implemented** | Alias of `constData()` |
| `void create(int, const void *)` / `create(QMetaType, const void *)` (deprecated) | **Not implemented** | Removed legacy internal helpers |
| `bool convert(int, void *) const` / `bool view(int, void *)` (deprecated internal) | **Not implemented** | No legacy conversion/view API |

## Equality and Comparison

| API | Status | Notes |
|-----|--------|-------|
| `bool operator==(const QVariant &, const QVariant &)` / `operator!=` | **Implemented** | Invalid == invalid; same-type via registered `QMetaType` equality callback; cross-type numeric promotion; NaN != NaN; `-0.0 == 0.0` |
| `bool equals(const QVariant &) const` | **Implemented** | Public here (protected in Qt); same implementation as `operator==` |
| `static QPartialOrdering compare(const QVariant &, const QVariant &)` | **Not implemented** | Requires ordering/three-way comparison support |
| `Q_DECLARE_EQUALITY_COMPARABLE` integration | **Not implemented** | Plain `operator==`/`operator!=` are provided instead |

Equality details:
- Same-type custom types and `QByteArray` use the type's registered
  `compare_equality` callback. A type registered without equality compares
  unequal even to itself, matching Qt's `isEqualityComparable() == false`
  behavior.
- Pointer types without callbacks compare stored pointer values.
- Cross-type equality is limited to numeric built-ins (`bool`, signed/unsigned
  integer types including `char`/`short`/`long`/`char16_t`/`char32_t`, and
  `float`/`double`). Non-numeric different types compare `false`.
- Enums, `QObject` pointer relations and custom conversion-based equality are
  not implemented.

## Conversion

| API | Status | Notes |
|-----|--------|-------|
| `bool canConvert(QMetaType targetType) const` | **Partial** | True only for identity conversion to the same valid registered type |
| `bool canConvert(int targetTypeId) const` (deprecated) | **Partial** | Identity-only, same rules |
| `template <typename T> bool canConvert() const` | **Partial** | Identity-only via `QMetaType::fromType<T>()` |
| `bool convert(QMetaType targetType)` | **Partial** | Same-type succeeds and leaves value unchanged. Cross-type/unsupported conversion returns `false` and replaces the variant with a typed-null target (or invalid if target is unknown/unregistered/not default-constructible), matching Qt's failure contract |
| `bool convert(int targetTypeId)` (deprecated) | **Partial** | Same as `convert(QMetaType)` |
| `template <typename T> bool canView() const` | **Not implemented** | Requires view registry |
| `bool canView(QMetaType targetType) const` | **Not implemented** | Requires view registry |
| `template <typename T> T view()` | **Not implemented** | Requires view registry |
| `QMetaType::registerConverter` / `QMetaType::convert` / `QMetaType::canConvert` | **Not implemented** | No converter registry yet |
| All `toInt()`, `toUInt()`, `toLongLong()`, `toULongLong()`, `toBool()`, `toDouble()`, `toFloat()`, `toReal()`, `toByteArray()`, `toBitArray()`, `toString()`, `toStringList()`, `toChar()`, `toDate()`, `toTime()`, `toDateTime()`, `toList()`, `toMap()`, `toHash()`, `toPoint*()`, `toRect*()`, `toSize*()`, `toLine*()`, `toLocale()`, `toRegularExpression()`, `toEasingCurve()`, `toUuid()`, `toUrl()`, `toJson*()`, `toModelIndex*()` | **Not implemented** | Require converters and/or missing Qt value types; no conversion methods are provided yet |
| `static const char *typeToName(int)` / `static Type nameToType(const char *)` (deprecated) | **Not implemented** | Deprecated Qt 5 helpers |

## Value Access

| API | Status | Notes |
|-----|--------|-------|
| `template <typename T> T *get_if(QVariant *v) noexcept` | **Implemented** | Type-checked; `nullptr` for null pointer, invalid variant or type mismatch; reproduces pointer-to-const matching rule |
| `template <typename T> const T *get_if(const QVariant *v) noexcept` | **Implemented** | Const form |
| `template <typename T> T &get(QVariant &v)` | **Implemented** | Unchecked precondition-based access |
| `template <typename T> const T &get(const QVariant &v)` | **Implemented** | Const form |
| `template <typename T> T &&get(QVariant &&v)` | **Implemented** | Rvalue form |
| `template <typename T> const T &&get(const QVariant &&v)` | **Implemented** | Const rvalue form |
| `template <typename T> T value() const &` | **Partial** | Returns `T` when exact type matches; otherwise returns `T{}` because no converter infrastructure exists (Qt would try converters before returning default). `value<QVariant>()` returns a copy |
| `template <typename T> T value() &&` | **Partial** | Moves value out on exact match when `T` is move-constructible, copies otherwise; mismatch returns `T{}`. `value<QVariant>()` moves the variant |
| `template <typename T> T qvariant_cast(const QVariant &)` | **Partial** | Forwards to `value<T>()` |
| `template <typename T> T qvariant_cast(QVariant &&)` | **Partial** | Forwards to `std::move(value).value<T>()` |
| `emplace<T>(Args&&...)` / initializer-list overload | **Not implemented** | Requires in-place construction API |
| `setValue<T>(T &&)` | **Implemented** | Assigns `QVariant::fromValue<std::decay_t<T>>(...)` |
| `setValue(const QVariant &)` / `setValue(QVariant &&)` | **Implemented** | Copy/move assignment |

## Factories and Meta-Type Integration

| API | Status | Notes |
|-----|--------|-------|
| `static QVariant fromMetaType(QMetaType type, const void *copy = nullptr)` | **Implemented** | Mirrors `QVariant(type, copy)`; supports arbitrary registered C++ types |
| `static QVariant fromValue(const T &value)` | **Implemented** | Constrained to copy-constructible + destructible types. Special cases: `std::nullptr_t` -> typed null ID 51, `QVariant` -> copy, `std::monostate` -> invalid |
| `static QVariant fromValue(T &&value)` | **Implemented** | Rvalue overload; moves when decayed type is move-constructible and argument is not const, copies otherwise (const rvalues are copied). Same special cases. Move-only and non-copyable types are rejected by SFINAE like Qt |
| `static QVariant copyConstruct(QMetaType type, const void *data)` | **Implemented** | Helper (private in Qt, public here); returns invalid on unsupported type/null data |
| `static QVariant moveConstruct(QMetaType type, void *data)` | **Implemented** | Helper (private in Qt, public here); invokes registered move constructor, preserving copyability requirement |
| `static QVariant fromStdVariant(const std::variant<Types...> &)` / rvalue overload | **Not implemented** | Deferred |
| `QMetaType::fromType<T>()` for arbitrary C++ types | **Implemented** | Goes through existing `QMetaType`/`QMetaTypeId` lazy registration and callbacks; no second type registry |
| `Q_DECLARE_METATYPE` / `Q_DECLARE_METATYPE_CUSTOM` | **Implemented** | Declared in `QMetaTypeId.h`; works with `QVariant::fromValue<T>()` and `metaType()` |
| `qvariant_cast<T>(...)` free template | **Partial** | Same limitation as `value<T>()` |

## Serialization and Debugging

| API | Status | Notes |
|-----|--------|-------|
| `operator>>(QDataStream &, QVariant &)` / `operator<<(QDataStream &, const QVariant &)` | **Not implemented** | Requires `QDataStream` and per-type stream operators |
| `QVariant::load(QDataStream &)` / `save(QDataStream &) const` | **Not implemented** | Requires `QDataStream` |
| `QDebug operator<<(QDebug, const QVariant &)` | **Not implemented** | Requires `QDebug` and debug-stream callback registry |

## Summary

| Category | Implemented | Partial | Not implemented / Depends / Deferred |
|----------|-------------|---------|--------------------------------------|
| Constructors/destructor | Default, copy/move, `QMetaType`, primitives, `QByteArray`, deleted pointer/`QMetaType::Type` | Deprecated `Type` enum subset | Other Qt value types, in-place/reference/value `fromStdVariant` etc. |
| Assignment/swap | Copy/move assign, member + free swap | — | — |
| Metadata/state | `userType`, `typeId`, `typeName`, `metaType`, `isValid`, `isNull`, `clear`, `detach`, `isDetached`, `data`, `constData` | — | Legacy `create`/`convert(int,void*)`/`view` |
| Equality | `==`, `!=`, `equals`, same-type callbacks, numeric promotion | — | `compare`, enum/QObject/C++20 equality integration |
| Value access | `get_if` (const/non-const), `get` (4 overloads), `setValue` | `value<T>()`/`qvariant_cast` (exact type only, default on mismatch) | `emplace`, `view<T>` |
| Conversion | — | Identity-only `canConvert`/`convert`; typed-null replacement on failure | Converter registry, all `to*`, view registry |
| Factories | `fromMetaType`, `fromValue` (l/rvalue), `copyConstruct`, `moveConstruct` | — | `fromStdVariant` |
| Serialization/debug | — | — | `QDataStream`, `QDebug` |

## Supported Stored Types

- Qt built-in primitives with constructors: `bool`, `int`, `unsigned int`,
  `qlonglong`, `qulonglong`, `float`, `double`.
- Additional built-in primitives through `QVariant::fromValue<T>()`:
  `long`, `unsigned long`, `char`, `signed char`, `unsigned char`, `short`,
  `unsigned short`, `char16_t`, `char32_t`, `std::nullptr_t`.
- Pointer types through `fromValue<T *>()`, including `void *`: valid variants
  whose `isNull()` reflects whether the stored pointer is null.
- `QByteArray` (deep copy/move, equality).
- Arbitrary copyable C++ types using `QMetaType` callbacks: trivial and
  non-trivial copy/move/destructors, over-aligned types (`alignas(128)`),
  non-default-constructible types via pointer/copy factories, equality-less
  types. Move-only/non-copyable types cannot be stored in `QVariant` because
  variants must remain copyable (matching Qt).
- `QString` is **not** supported yet: its `QMetaType` entry is an unregistered
  placeholder, so `QVariant(QMetaType::QString)` and conversion to it produce
  invalid variants.

## Dependencies / Deferred Modules

- **`QString` and other Qt value types** — constructors, `to*` methods and
  many converters depend on real implementations that do not exist in this
  tree.
- **Converter/view registries** — needed for cross-type conversion,
  `canConvert` beyond identity, `value<T>()` conversion fallback, `view<T>`,
  and all `toInt()`/`toString()`/... methods.
- **`QDataStream` / `QDebug`** — needed for `save`/`load` and stream output.
- **`QObject` / meta-object system** — needed for enum comparison/conversion,
  `QObject*` relations and `metaObject()`-based behavior.
- **`QVariant::compare` / ordering** — depends on per-type ordering
  callbacks (`QMetaType::isOrdered`).
