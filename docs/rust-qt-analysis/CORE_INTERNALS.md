# Core Internals — Qt Core Deep Analysis

## 1. Architectural Overview

Qt Core implements a **dual-layer architecture**:
1. **Public API layer** — value types, containers, string handling, threading primitives
2. **Meta-object layer** — QObject, signals/slots, properties, runtime introspection

All components are organized under `qtbase/src/corelib/` with ~540 public headers and ~1000+ implementation files.

### Directory Structure

```
corelib/
├── global/          # qglobal.h, qcompilerdetection.h, qlogging.h, qflags.h
├── kernel/          # QObject, QMetaObject, QMetaType, QProperty
├── containers/      # QList, QVector, QHash, QMap, QSet, QArrayData
├── text/            # QString, QByteArray, QStringView, QTextStream
├── character/       # QChar, QTextCodec, QUTFCodec
├── event/           # QEvent, QCoreApplication, QEventLoop, QTimer
├── thread/          # QThread, QMutex, QAtomic, QSemaphore, QWaitCondition
├── io/              # QIODevice, QFile, QDir, QBuffer, QTemporaryFile
├── time/            # QDate, QTime, QDateTime, QTimeZone, QLocale
├── serialization/   # QJsonDocument, QJsonArray, QJsonObject, QJsonValue
├── plugin/          # QPluginLoader, QFactoryLoader, QSharedExtension
├── tools/           # QBuffer, QSettings, QDebug, QDataStream
├── xml/             # QXmlStreamReader, QXmlStreamWriter
├── jni/             # JNI bridge (Android)
├── platform/        # Platform-specific types (QOperatingSystemVersion, etc.)
└── tools/qrandom/   # Random number generation
```

## 2. QArrayData — The Memory Foundation

### Source Files
- `qtbase/src/corelib/tools/qarraydata.h`

### Structure

```cpp
struct QArrayData {
    QBasicAtomicInt ref_;       // Reference count for implicit sharing
    ArrayOptions flags;          // Flags (CapacityReserved = 0x1)
    qsizetype alloc;             // Allocated capacity in elements
};
```

### Key Implementation Details

1. **Reference counting:** Uses `QBasicAtomicInt` for lock-free ref counting. `ref()` always returns true (for backward compatibility). `deref()` returns true if last reference.

2. **Allocation pattern:** `QArrayData::allocate()` takes `objectSize`, `alignment`, and `capacity`. It allocates: `sizeof(QArrayData) + objectSize * capacity + alignment_padding`.

3. **QTypedArrayData<T>:** Template specialization that knows the element size and alignment:

```cpp
template <typename T>
struct QTypedArrayData : QArrayData {
    // Allocation with proper alignment and type size
    static T *allocate(qsizetype capacity);
    static void deallocate(T *data);
    static T *reallocate(T *oldData, qsizetype oldCapacity, qsizetype newCapacity);
};
```

4. **Copy-on-Write:** `needsDetach()` checks `ref_ > 1`. If true, the data must be cloned before mutation.

### Source Evidence

The `allocate()` implementation at `qtbase/src/corelib/tools/qarraydata.cpp`:
- Aligns allocation to platform cache line (64 bytes)
- Stores header before data: `reinterpret_cast<QArrayData*>(data) - 1`
- Uses `std::malloc`/`std::free` for allocation

## 3. QArrayDataPointer — Smart Container Pointer

### Source Files
- `qtbase/src/corelib/tools/qarraydatapointer.h`

### Structure

```cpp
template <typename T>
class QArrayDataPointer {
    T *ptr;              // Data pointer (may be offset from d->data)
    qsizetype size;      // Current size
    Data *d;             // QTypedArrayData<T> header
};
```

### Key Implementation Details

1. **Offset addressing:** `ptr` may not equal `d->data()`. This allows `insert()` at the beginning without reallocating — using pre-allocated free space.

2. **Free space management:**
   - `freeSpaceAtBegin()`: number of elements before `ptr`
   - `freeSpaceAtEnd()`: number of elements after `ptr + size`
   - `tryReadjustFreeSpace()`: intelligently shifts data within the allocation to maximize future insertions

3. **Implicit sharing:**
   ```cpp
   QArrayDataPointer(const QArrayDataPointer &o) : ptr(o.ptr), size(o.size), d(o.d) {
       if (d) d->ref.ref();
   }
   ~QArrayDataPointer() {
       if (d && !d->ref.deref()) deallocate();
   }
   void detach() {
       if (isShared()) { reallocate(size, size); }
   }
   ```

4. **Reallocation strategy:** Grows by `newCapacity = max(oldCapacity * 2, needed)`.

## 4. QString — UTF-16 String

### Source Files
- `qtbase/src/corelib/text/qstring.h`
- `qtbase/src/corelib/text/qstring.cpp`
- `qtbase/src/corelib/text/qstringbuilder.h`

### Internal Representation

```cpp
class QString {
    typedef QArrayDataPointer<char16_t> DataPointer;
    DataPointer d;  // Same pattern as QList
};
```

### Key Implementation Details

1. **UTF-16LE encoding:** Each character is `char16_t` (2 bytes). Unicode characters > U+FFFF use surrogate pairs:

```cpp
// Source: qstring.cpp
static char16_t highSurrogate(char32_t ucs4) {
    return char16_t((ucs4 >> 10) + 0xd7c0);
}
static char16_t lowSurrogate(char32_t ucs4) {
    return char16_t(ucs4 % 0x400 + 0xdc00);
}
```

2. **Null-terminated:** Always ends with a null character for C API compatibility. `constData()` returns null-terminated pointer.

3. **Implicit sharing (CoW):** Uses `QArrayDataPointer<char16_t>`. Copy is O(1). Mutation triggers detach.

4. **Latin-1 optimization:** QString does NOT store a separate flag for Latin-1 — ALL QStrings store UTF-16. However, `toLatin1()` and `fromLatin1()` are highly optimized for the common case.

5. **QStringView:** Zero-copy read-only view:

```cpp
class QStringView {
    const storage_type *m_data;
    qsizetype m_size;
};
```
- Can be constructed from `QString`, `QChar*`, `std::string_view` (C++23)
- Most Qt string methods accept `QStringView` instead of `const QString&` to avoid unnecessary copies
- All methods are `constexpr` where possible

6. **QStringBuilder:** Expression template system for efficient string concatenation:

```cpp
// Source: qstringbuilder.h
auto result = QString("Hello") % ' ' % "World" % '!';
```
- Avoids temporary QString allocations
- Builder types are lightweight expression templates

### Performance Characteristics

| Operation | Complexity | Notes |
|-----------|-----------|-------|
| `size()` | O(1) | Stored in `d->size` |
| `operator[]` | O(1) | Returns QChar by value |
| `at()` | O(1) | Bounds-checked |
| `append()` | O(1) amortized | Grows capacity exponentially |
| `prepend()` | O(n) | May shift all elements |
| `insert()` | O(n) | Shifts elements |
| `remove()` | O(n) | Shifts elements |
| `indexOf()` | O(n) | UTF-16 search |
| `replace()` | O(n) | Creates new data |
| `toUtf8()` | O(n) | Allocates new buffer |
| `toLatin1()` | O(n) | Allocates new buffer |
| `isSharedWith()` | O(1) | Pointer comparison on `d` |

## 5. QByteArray — Byte Array

### Source Files
- `qtbase/src/corelib/text/qbytearray.h`
- `qtbase/src/corelib/text/qbytearray.cpp`

### Internal Representation

```cpp
class QByteArray {
    using DataPointer = QArrayDataPointer<char>;
    DataPointer d;
};
```

### Key Implementation Details

1. **Same memory model as QString:** Uses `QArrayDataPointer<char>`.

2. **Null vs Empty distinction:**
   ```cpp
   // Null: size == 0 AND data() == nullptr (points to _empty static)
   // Empty: size == 0 AND data() != nullptr (detached)
   bool isNull() const { return size() == 0 && !isDetached(); }
   bool isEmpty() const { return size() == 0; }
   ```
   - `null` — default-constructed or assigned from `nullptr`
   - `empty` — explicitly created empty array

3. **`fromRawData()`:** Creates a QByteArray without copying:
   ```cpp
   static QByteArray fromRawData(const char *data, qsizetype size);
   ```
   - The caller must ensure the data outlives the QByteArray

4. **Base64 encoding:** Full RFC 4648 support (standard + URL-safe + no-padding).

5. **Hash value:** `qHash()` specialization returns stored hash if already computed.

## 6. Containers — QList, QHash, QMap

### QList / QVector

**Source:** `qtbase/src/corelib/tools/qlist.h`, `qvector.h`

In Qt 6, `QList<T>` and `QVector<T>` are **the same type**. `QVector<T>` is a typedef for `QList<T>`.

- Contiguous storage: elements are stored in a contiguous heap block
- Random access iterators: `T*` pointers
- Implicit sharing via `QArrayDataPointer<T>`
- Capacity growth: doubles on each reallocation

### QHash — Hash Table

**Source:** `qtbase/src/corelib/tools/qhash.h`

#### Span-Based Architecture

```cpp
// Each span contains 128 slots
static constexpr int NEntries = 1 << 7;  // 128

struct Span {
    char offsets[128];      // Index into entries[] or 0xFF (UnusedEntry)
    // Entries follow immediately after offsets
    // Entry[N] is at: reinterpret_cast<Entry*>(offsets) + N
};
```

#### Bucket Calculation

```cpp
bucket = hash & (numBuckets - 1)
span_index = bucket >> 7       // bucket / 128
local_index = bucket & 127     // bucket % 128
```

#### Key Implementation Details

1. **Incremental growth:** Spans grow in increments to avoid excessive copying:
   - First 3/8 of span: no new span
   - Next 5/8 of span: +1 new span
   - Remaining: +1/8 of NEntries new entries

2. **Linear probing:** Collisions resolved by linear scan until empty slot found.

3. **Hash seed:** Each QHash has a random seed (set on construction) to prevent hash-flooding DoS attacks. Seed is mixed with the raw hash.

4. **Load factor:** Rehash when `size >= numBuckets / 2` (50% full).

5. **Iterator invalidation:** Only invalidated on rehash (grow), not on insert/remove (unless the removed element is the iterator itself).

#### MultiNode for QMultiHash

```cpp
template <typename Key, typename T>
struct MultiNode {
    Key key;
    MultiNodeChain<T> *value;  // Linked list of values for same key
};
```

### QMap — Red-Black Tree

**Source:** `qtbase/src/corelib/tools/qmap.h`

#### Implementation

```cpp
// QMap wraps std::map with implicit sharing
class QMapData : public QSharedData {
    std::map<Key, T> m;
};

template <class Key, class T>
class QMap {
    QtPrivate::QExplicitlySharedDataPointerV2<QMapData> d;
};
```

#### Key Details

1. **Wrapped by implicit sharing:** The core is `std::map<Key, T>`, wrapped in `QSharedData` for CoW.

2. **Copy-on-Write for erase:** When erasing, QMap may create a new `QMapData` copy only for the affected path (not full copy).

3. **Bidirectional iterators:** Via `std::map::iterator`.

4. **Iterator invalidation:** Only invalidated for the erased element. Other iterators remain valid.

### QSet — Hash Set

**Source:** `qtbase/src/corelib/tools/qset.h`

```cpp
template <class T>
class QSet {
    typedef QHash<T, QHashDummyValue> Hash;
    Hash q_hash;
};
```

QSet is simply `QHash<T, QHashDummyValue>`. The value is a dummy placeholder.

## 7. QVariant — Generic Value Container

### Source Files
- `qtbase/src/corelib/kernel/qvariant.h`
- `qtbase/src/corelib/kernel/qvariant.cpp`

### Internal Representation

```cpp
struct Private {
    static constexpr size_t MaxInternalSize = 3 * sizeof(void *);  // 24 bytes

    union {
        uchar data[MaxInternalSize];   // Inline storage for small values
        PrivateShared *shared;         // Heap storage for large values
        double _forAlignment;
    } data;

    quintptr is_shared : 1;    // 1 bit: uses shared data?
    quintptr is_null : 1;      // 1 bit: null value?
    quintptr packedType : 60;  // 60 bits: type ID (QMetaType pointer shifted by 2)
};
```

### Strategy

| Value Size | Strategy |
|------------|----------|
| ≤ 24 bytes, relocatable, align ≤ 8 | **Inline storage** — data stored directly in `data.data[]` |
| > 24 bytes or non-relocatable | **Heap storage** — `PrivateShared` on heap |

### PrivateShared

```cpp
struct PrivateShared {
    QAtomicInt ref;
    int offset;  // Offset of data from start of PrivateShared
    // Data starts at: reinterpret_cast<char*>(this) + offset
};
```

### Type System Integration

- `packedType` stores a shifted pointer to `QMetaType::QMetaTypeInterface`
- `typeId()` retrieves the QMetaType ID
- Supports `std::in_place_type<T>` for in-place construction
- Reference API (`Qt::Reference<Indirect>`) allows in-place modification through QVariant

## 8. QSharedPointer and QScopedPointer

### QSharedPointer

**Source:** `qtbase/src/corelib/tools/qsharedpointer.h`, `qsharedpointer_impl.h`

#### Control Block

```cpp
struct ExternalRefCountData {
    QBasicAtomicInt weakref;    // Weak reference count
    QBasicAtomicInt strongref;  // Strong reference count (ownership)
    DestroyerFn destroyer;      // Custom destruction function
};
```

#### Contiguous Allocation

```cpp
// QSharedPointer::create() allocates in a single block:
struct ExternalRefCountWithContiguousData : public ExternalRefCountData {
    std::aligned_storage_t<sizeof(T), alignof(T)> data;  // Object stored inline
};
```

#### QObject Special Case

For QObject-derived types, shared pointers share a single control block regardless of how the object was allocated:

```cpp
// All QSharedPointer<QWidget> pointing to the same QWidget share control
QObject *obj = new QWidget;
QSharedPointer<QWidget> sp1(obj);
QSharedPointer<QObject> sp2 = sp1;  // Same control block as sp1
```

### QScopedPointer

**Source:** `qtbase/src/corelib/tools/qscopedpointer.h`

Simple RAII ownership wrapper:
```cpp
template <typename T, typename Cleanup = QScopedPointerDeleter<T>>
class QScopedPointer {
    T *d;
public:
    ~QScopedPointer() { Cleanup::cleanup(d); }
    // No copy, no move (pre-C++11 style)
    // Qt 6.2+ supports std::unique_ptr as alternative
};
```

## 9. QDate, QTime, QDateTime

### Source Files
- `qtbase/src/corelib/time/qdatetime.h`
- `qtbase/src/corelib/time/qdatetime.cpp`

### QDate — Julian Day Number

```cpp
class QDate {
    qint64 jd;  // Julian Day Number
};
```
- Julian Day Number: days since -4713-01-01 (Julian calendar)
- Range: `minJd()` to `maxJd()` (approx. 4713 BC to 4713 AD)
- `isValid()`: checks if `jd` is within valid Gregorian range

### QTime — Milliseconds Since Midnight

```cpp
class QTime {
    int mds;  // Milliseconds since start of day (0..86399999)
};
```
- `NullTime = -1` represents a null time
- Precision: milliseconds

### QDateTime — Union of Inline and Heap Storage

```cpp
class QDateTime {
    union Data {
        QDateTimePrivate *d;   // Heap: full date/time with timezone
        ShortData data;        // Inline: optimized short format (no timezone)
    };
};

struct ShortData {
    qint64 status : 8;    // Flags (valid, isLocalTime, etc.)
    qint64 msecs : 56;    // Milliseconds offset from epoch
};
```

### Short Data Optimization

When no timezone is needed, QDateTime stores everything in 8 bytes:
- 8 bits: status flags
- 56 bits: milliseconds from epoch

When timezone IS needed, it allocates `QDateTimePrivate` on the heap containing:
- `QTimeZone`
- Full Julian day number
- Time of day

## 10. QRegularExpression — PCRE2 Wrapper

### Source Files
- `qtbase/src/corelib/text/qregularexpression.h`
- `qtbase/src/corelib/text/qregularexpression.cpp`

### Implementation

```cpp
class QRegularExpression {
    QExplicitlySharedDataPointer<QRegularExpressionPrivate> d;
};
```

- Wraps **PCRE2** (POSIX Extended Regular Expressions)
- `QRegularExpressionPrivate` contains `pcre2_regex` compiled pattern
- Implicit sharing via `QExplicitlySharedDataPointer`

### QRegularExpressionMatch

```cpp
class QRegularExpressionMatch {
    QExplicitlySharedDataPointer<QRegularExpressionMatchPrivate> d;
};
```
- Stores match results (captured groups)
- `captured(n)`, `capturedStart(n)`, `capturedLength(n)`
- `hasMatch()`, `isValid()`

### QRegularExpressionMatchIterator

```cpp
class QRegularExpressionMatchIterator {
    QRegularExpressionPrivate *d;
    qsizetype currentPos;
    QRegularExpressionMatch currentMatch;
};
```
- Iterator over all matches in a string
- Implicit sharing for cheap copy

## 11. JSON Support — CBOR-Based

### Source Files
- `qtbase/src/corelib/serialization/qjsonvalue.h`
- `qtbase/src/corelib/serialization/qjsondocument.h`

### Architecture

```
QJsonValue
  └── QCborValue (from tinycbor)

QJsonDocument
  └── QJsonDocumentPrivate

QJsonArray
  └── QVarLengthArray<QJsonValue>

QJsonObject
  └── QMap<QString, QJsonValue>
```

### Key Details

1. **QJsonValue** is based on `QCborValue` (Concise Binary Object Representation from tinycbor). This means JSON and CBOR share the same underlying data representation.

2. **QJsonValue types:** Null, Bool, Double, String, Array, Object, Undefined.

3. **Implicit sharing:** Containers use `QExplicitlySharedDataPointer<QCborContainerPrivate>`.

4. **QJsonDocument** uses explicit d-pointer (not implicit sharing):
   ```cpp
   class QJsonDocument {
       QJsonDocumentPrivate *d;
   };
   ```
   - `detach()` for copy-on-write
   - `isNull()`: `d == nullptr`

## 12. Platform-Independent Types

### QOperatingSystemVersion

**Source:** `qtbase/src/corelib/platform/qoperatingsystemversion.h`

```cpp
class QOperatingSystemVersion {
    enum Platform { Windows, MacOS, IOS, Android, ... };
    Platform m_platform;
    quint8 m_major;
    quint8 m_minor;
    quint16 m_patch;
};
```
- Cross-platform OS version detection
- Used by feature auto-detection

### QSysInfo

**Source:** `qtbase/src/corelib/platform/qsysinfo.h`

Static utility for system information:
- `buildKey()`: unique build identifier
- `machineHostName()`, `productName()`, `productType()`, `productVersion()`
- `buildCpuArchitecture()`, `hostCpuArchitecture()`
- `bigEndian()`, `littleEndian()`

## 13. Logging and Debugging

### QLoggingCategory

**Source:** `qtbase/src/corelib/global/qlogging.h`, `qlogging.cpp`

```cpp
class QLoggingCategory {
    const char *name;           // Category name (e.g., "qt.network.ssl")
    quint32 hash;               // Precomputed hash of name
    uint rules : 16;            // Category rules (debug, info, warning, critical, fatal)
    uint savedRules : 16;
    QAtomicInt qtRules;
};
```

### Log Rules

Rules are configured via:
- Environment variable: `QT_LOGGING_RULES`
- File: `qtlogging.ini`
- Runtime: `QLoggingCategory::setFilterRules()`

Format: `"category.debug=true"`, `"*.warning=false"`, etc.

### QDebug

**Source:** `qtbase/src/corelib/tools/qdebug.h`

Stream-style debug output:
```cpp
QDebug() << "value:" << 42;
```
- `QTextStream`-like API
- Automatic type handling via `operator<<` overloads
- `nospace()`, `quoted()` helpers
- Can redirect to file, string, or custom sink

## 14. Memory Model Summary

| Type | Storage | Sharing | Allocation |
|------|---------|---------|------------|
| `QArrayData` | Heap | Ref-count | `malloc` + aligned |
| `QString` | Heap (UTF-16) | Implicit CoW | Via QArrayDataPointer |
| `QByteArray` | Heap (char) | Implicit CoW | Via QArrayDataPointer |
| `QList<T>` | Heap (contiguous) | Implicit CoW | Via QArrayDataPointer<T> |
| `QHash<K,V>` | Heap (spans) | Implicit CoW | Span-based allocation |
| `QMap<K,V>` | Heap (RB-tree) | Implicit CoW | std::map + QSharedData |
| `QVariant` | Inline (≤24B) or Heap | No | Inline storage or malloc |
| `QSharedPointer<T>` | Heap (contiguous) | Explicit ref-count | Single allocation |
| `QWeakPointer<T>` | Heap (control block) | Explicit weak ref | Shares with QSharedPointer |
| `QScopedPointer<T>` | Heap | Exclusive (no sharing) | `new T()` |
| `QDate` | Inline (qint64) | No | Stack only |
| `QTime` | Inline (int) | No | Stack only |
| `QDateTime` | Inline or Heap | No | Short data optimized |
| `QUuid` | Inline (16B) | No | Stack only |
| `QRegularExpression` | Heap (d-pointer) | Implicit CoW | PCRE2 compiled pattern |
| `QJsonValue` | Heap (CBOR) | Implicit CoW | tinycbor-based |
