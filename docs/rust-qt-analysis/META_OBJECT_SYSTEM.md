# Meta Object System — QObject, QMetaObject, QMetaType, Signals/Slots

## 1. Architectural Overview

The Qt Meta-Object System is the **central nervous system** of Qt. It provides:
- Runtime type information (RTTI) for QObject-derived classes
- Signal/slot mechanism for object communication
- Property system with get/set/notify support
- Dynamic property registration
- Cross-language introspection (QML, scripting)

### Key Components

| Component | File | Purpose |
|-----------|------|---------|
| `QMetaObject` | `kernel/qmetaobject.h` | Static metadata for a class |
| `QObject` | `kernel/qobject.h` | Base class for managed objects |
| `QMetaType` | `kernel/qmetatype.h` | Generic type registry |
| `QMetaMethod` | `kernel/qmetatype.h` | Method introspection |
| `QMetaProperty` | `kernel/qmetatype.h` | Property introspection |
| `QProperty` | `kernel/qproperty.h` | Reactive property with bindings |
| `QBindable` | `kernel/qbindableproperty.h` | Bindable property interface |

## 2. QObject — Core Class

### Source Files
- `qtbase/src/corelib/kernel/qobject.h`
- `qtbase/src/corelib/kernel/qobject.cpp`
- `qtbase/src/corelib/kernel/qobject_p.h`
- `qtbase/src/corelib/kernel/qobject_p_p.h`

### QObjectData — Lightweight Base Structure

```cpp
class QObjectData {
public:
    QObject *q_ptr;              // Pointer to QObject (for d-ptr pattern)
    QObject *parent;             // Parent object
    QObjectList children;        // Child objects
    uint isWidget : 1;           // Is a widget
    uint blockSig : 1;           // Signals blocked?
    uint wasDeleted : 1;         // Deleting this object
    uint isDeletingChildren : 1; // Deleting children recursively
    uint sendChildEvents : 1;    // Send child events to parent
    uint receiveChildEvents : 1; // Receive child events
    uint isWindow : 1;           // Is a window
    uint deleteLaterCalled : 1;  // deleteLater() was called
    uint isQuickItem : 1;        // Is a QQuickItem
    uint willBeWidget : 1;       // Will become a widget
    uint wasWidget : 1;          // Was a widget
    uint receiveParentEvents : 1;
    uint unused : 20;
    QAtomicInt postedEvents;     // Number of posted events
    QDynamicMetaObjectData *metaObject;
    QBindingStorage bindingStorage;
};
```

**Critical design:** `QObjectData` has a pure virtual destructor (`virtual ~QObjectData() = 0`), making it an abstract base. This allows Qt to store `QObjectData*` without knowing the full type of `QObject`.

### QObjectPrivate — Full Private Implementation

```cpp
class QObjectPrivate : public QObjectData {
public:
    ExtraData *extraData;                    // Object name, dynamic properties, event filters
    QAtomicPointer<QThreadData> threadData;   // Thread affinity
    QAtomicPointer<ConnectionData> connections; // Signal/slot connections
    union {
        QDeclarativePrivate *declarativeData;
        QObjectChildRemovalHandler *childRemovalHandler;
    };
    QAtomicPointer<ExternalRefCountData> sharedRefcount;
    QBindingStorage bindingStorage;

    // Helper functions
    static QObjectPrivate *get(QObject *o);
    static QObjectPrivate *get(const QObject *o);
};
```

### QObjectPrivate::ExtraData — Lazily Allocated

```cpp
class QObjectPrivate::ExtraData {
    QList<QByteArray> propertyNames;           // Dynamic property names
    QList<QVariant> propertyValues;            // Dynamic property values
    QList<QPointer<QObject>> eventFilters;     // Installed event filters
    QObjectCompatProperty<QString, ...> objectName;  // objectName with bindings
    QBindingStorage bindingStorage;
};
```

## 3. Object Lifecycle

### Construction

```cpp
// qobject.cpp
QObject::QObject(QObject *parent) {
    QObjectPrivate *d = new QObjectPrivate;
    d->q_ptr = this;
    d->threadData = QThreadData::current();  // Thread affinity on construction
    d->extraData = nullptr;
    d->connections = nullptr;
    
    // Register with thread data
    d->threadData->cbs.create.emplaceback(this, CreateType::QObject);
    
    // Add to parent if provided
    if (parent) {
        parent->d_func()->children.append(this);
        setThreadDataHelper(nullptr);
    }
}
```

### Destruction

```cpp
QObject::~QObject() {
    QObjectPrivate *d = d_func();
    
    if (!d->wasDeleted) {
        // If object has a parent, remove it
        if (d->parent) {
            d->parent->d_func()->children.removeOne(this);
        }
    }
    
    // Clean up connections
    if (d->connections) {
        d->connections->cleanOrphanedConnections();
    }
    
    // Notify child deletion
    if (d->wasDeleted && d->parent) {
        QChildEvent *event = new QChildEvent(QEvent::ChildRemoved, this);
        QCoreApplication::sendEvent(d->parent, event);
    }
    
    delete d;
}
```

### deleteLater() — Deferred Deletion

```cpp
void QObject::deleteLater() {
    if (!d_func()->deleteLaterCalled) {
        d_func()->deleteLaterCalled = true;
        QCoreApplication::postEvent(this, new QDeferredDeleteEvent);
    }
}
```

Deferred deletion is processed in `QCoreApplicationPrivate::sendPostedEvents()`:
- Only when event loop depth allows (not during nested event loops)
- `QDeferredDeleteEvent` triggers actual `delete this`

## 4. QObject Connection System

### Source: `qtbase/src/corelib/kernel/qobject_p_p.h`

### QObjectPrivate::Connection — The Fundamental Unit

```cpp
class QObjectPrivate::Connection : public ConnectionOrSignalVector {
    // Previous connection in the receiver's list (bidirectional)
    Connection **prev;
    
    // Next connection in the signal's list
    QAtomicPointer<Connection> nextConnectionList;
    
    // Previous connection in the signal's list (for removal)
    Connection *prevConnectionList;
    
    // Sender object
    QObject *sender;
    
    // Receiver object (atomic for thread safety)
    QAtomicPointer<QObject> receiver;
    
    // Receiver's thread data (atomic)
    QAtomicPointer<QThreadData> receiverThreadData;
    
    // Slot object (function pointer for functor slots)
    union {
        StaticMetaCallFunction callFunction;   // Old-style string-based
        QSlotObjectBase *slotObj;               // New-style functor-based
    };
    
    // Argument types (for queued connections)
    QAtomicPointer<const int> argumentTypes;
    
    // Reference counter
    QAtomicInteger<uint> ref_;
    
    // Unique connection ID
    QAtomicInteger<uint> id;
    
    // Method index and signal index
    ushort method_offset;
    ushort method_relative;
    signed int signal_index : 27;
    
    // Connection type: 0=auto, 1=direct, 2=queued, 3=blocking
    ushort connectionType : 2;
    ushort isSlotObject : 1;
    ushort ownArgumentTypes : 1;
    ushort isSingleShot : 1;
};
```

### QObjectPrivate::ConnectionData — Container for All Connections

```cpp
class QObjectPrivate::ConnectionData {
    QAtomicInteger<uint> currentConnectionId;
    QAtomicInt ref;
    QAtomicPointer<SignalVector> signalVector;  // Per-sender signal lists
    Connection *senders;                        // Bidirectional list to receiver
    Sender *currentSender;                      // Current activation context
    std::atomic<TaggedSignalVector> orphaned;   // Connections being removed
};
```

### SignalVector — Over-Aligned Array

```cpp
// SignalVector is allocated as a single over-aligned block:
struct SignalVector {
    ConnectionList at(0);   // signal 0 connections
    ConnectionList at(1);   // signal 1 connections
    // ...
    // Size determined at runtime: numSignals * sizeof(ConnectionList)
};
```

`ConnectionList` is a singly-linked list using `QAtomicPointer`:
```cpp
struct ConnectionList {
    QAtomicPointer<Connection> first;
    QAtomicPointer<Connection> last;
};
```

### QObjectPrivate::Sender — Activation Context

```cpp
class QObjectPrivate::Sender {
    Sender *previous;     // Previous sender in stack
    QObject *receiver;    // The receiving object
    QObject *sender;      // The emitting object
    int signal;           // Signal index
};
```

Created via RAII during signal emission. Automatically cleaned up.

## 5. Signal/Slot Connection Mechanism

### QObject::connect() — String-Based API

```cpp
// qobject.cpp: QObject::connect()
QMetaObject::Connection QObject::connect(
    const QObject *sender, const char *signal,
    const QObject *receiver, const char *method,
    Qt::ConnectionType type = Qt::AutoConnection)
{
    // 1. Parse signal name and argument types from SIGNAL(...) string
    // 2. Find signal index in sender's metaObject
    // 3. Parse method name and check it's a slot
    // 4. Find slot index in receiver's metaObject
    // 5. Check argument type compatibility
    // 6. Verify types are registered for queued connections
    // 7. Create Connection object and link into lists
}
```

### QObjectPrivate::connectImpl() — Internal Implementation

```cpp
// qobject.cpp
bool QObjectPrivate::connectImpl(
    const QObject *sender, int signal_index,
    const QObject *receiver, int method_index,
    QSlotObjectBase *slotObj,
    const int *argTypes,
    Qt::ConnectionType type,
    bool isSingleShot,
    uint *connectionId)
{
    // 1. Lock sender and receiver mutexes
    QOrderedMutexLocker locker(
        signalSlotLocker(sender),
        signalSlotLocker(receiver)
    );
    
    // 2. If Qt::UniqueConnection, check for existing connection
    if (type == Qt::UniqueConnection) {
        // Check all connections for same signal + slot pair
    }
    
    // 3. Create Connection object
    auto *c = new Connection;
    c->sender = sender;
    c->receiver = receiver;
    c->receiverThreadData = get(receiver)->threadData.loadAcquire();
    c->connectionType = type;
    c->slotObj = slotObj;
    c->argumentTypes = argTypes;
    c->isSingleShot = isSingleShot;
    c->ref_.set(2);  // One ref for list, one for explicit disconnect
    
    // 4. Add to signalVector (sender side)
    ensureConnectionData(sender);
    cd->resizeSignalVector(signal_index + 1);
    cd->signalVector->at(signal_index).append(c);
    
    // 5. Add to senders list (receiver side)
    ensureConnectionData(receiver);
    c->prev = &cd->senders;
    c->nextConnectionList = cd->senders;
    if (cd->senders) cd->senders->prev = &c->nextConnectionList;
    cd->senders = c;
    
    // 6. Call connectNotify virtual callback
    get(sender)->connectNotify(Method(signal_index));
    
    return true;
}
```

### Thread Affinity and Connection Type

```cpp
// AutoConnection logic
if (type == Qt::AutoConnection) {
    bool inSenderThread = (receiverThreadData == senderThreadData);
    type = inSenderThread 
        ? Qt::DirectConnection 
        : Qt::QueuedConnection;
}
```

## 6. Signal Activation — doActivate()

### Source: `qtbase/src/corelib/kernel/qobject.cpp` (line ~1900+)

```cpp
// qobject.cpp: doActivate<T>()
template <typename T>
void doActivate(QObject *sender, int signal_index, T &&...argv) {
    QObjectPrivate *sp = sender->d_func();
    
    // 1. Check if signals are blocked
    if (sp->blockSig) return;
    
    // 2. Check declarative data (QML integration)
    if (sp->declarativeData && sp->declarativeData->signalEmitted) {
        sp->declarativeData->signalEmitted(...);
    }
    
    // 3. Get connections for this signal
    QObjectPrivate *s = sp;
    auto *cd = s->connections.loadAcquire();
    if (!cd || !cd->signalVector) return;
    
    // 4. Get signal list
    auto &list = cd->signalVector->at(signal_index);
    Connection *c = list.first.loadAcquire();
    
    // 5. Process connections
    while (c) {
        bool nextInList = c->nextConnectionList.loadAcquire();
        
        // Determine connection type
        Qt::ConnectionType connType = Qt::ConnectionType(c->connectionType);
        
        if (connType == Qt::DirectConnection) {
            // Direct call: execute slot immediately on this thread
            c->callSlotObject(receiver, argv...);
        }
        else if (connType == Qt::QueuedConnection) {
            // Queue event: post QMetaCallEvent to receiver's event loop
            queuedActivate(sender, signal_index, c, argv...);
        }
        else if (connType == Qt::BlockingQueuedConnection) {
            // Queue + wait: same as queued but blocks until complete
            blockingQueuedActivate(sender, signal_index, c, argv...);
        }
        
        // 6. Single-shot: disconnect after first emit
        if (c->isSingleShot) {
            // Remove connection
        }
        
        c = nextInList ? *nextInList : nullptr;
    }
}
```

### Queued Connection Event Processing

```cpp
// Queued connections work via events:
// 1. QMetaCallEvent is posted to receiver's thread
// 2. Event loop picks it up in sendPostedEvents()
// 3. QMetaCallEvent::placeMetaCall() calls the slot

class QMetaCallEvent : public QEvent {
    QSlotObjectBase *slotObj;
    int methodRelative;
    int *argTypes;
    void **args;
    
    void placeMetaCall(QObject *object, void **argv) {
        object->qt_metacall(QMetaObject::InvokeMetaMethod, methodRelative, argv);
    }
};
```

## 7. QMetaObject — Static Metadata

### Source Files
- `qtbase/src/corelib/kernel/qmetaobject.h`
- `qtbase/src/corelib/kernel/qmetaobject_p.h`

### QMetaObject Structure

```cpp
class Q_CORE_EXPORT QMetaObject {
private:
    struct {
        // Raw uint array with:
        // [0]   revision
        // [1]   className (index into stringdata)
        // [2]   classInfoCount
        // [3]   classInfoData (offsets into data[])
        // [4]   methodCount
        // [5]   methodData (offsets into data[])
        // [6]   propertyCount
        // [7]   propertyData (offsets into data[])
        // [8]   enumeratorCount
        // [9]   enumeratorData (offsets into data[])
        // [10]  constructorCount
        // [11]  constructorData
        // [12]  flags
        // [13]  signalCount (exclusive of signals in methodCount)
        const uint *data;
        
        // Null-terminated strings (offset by length prefix)
        const char *stringdata;
        
        // Meta types for properties/enums
        const QMetaType **metaTypes;
        
        // Superclass meta-object
        const QMetaObject *superdata;
        
        // Related meta-objects (for QML)
        const void **relatedMetaObjects;
        
        // Static metacall function
        void (*static_metacall)(QMetaObject::Call, int, void **);
        
        // Constructor
        Constructor constructor;
    } d;
    
public:
    // Accessors
    int revision() const;
    const char *className() const;
    int methodCount() const;
    int propertyCount() const;
    // ...
};
```

### data[] Array Layout

Each `IntsPerMethod` (6) uint entries describe a method:
```
[nameIndex, paramCount, paramOffsets, tagIndex, flags, metaTypeIndex]
```

Each `IntsPerProperty` (5) uint entries describe a property:
```
[nameIndex, type, flags, notifySignalIndex, revision]
```

### QMetaObjectPrivate — Data Extraction

```cpp
class QMetaObjectPrivate {
public:
    static int revision(const QMetaObject *mo);
    static const char *className(const QMetaObject *mo);
    static int classInfoCount(const QMetaObject *mo);
    static int methodCount(const QMetaObject *mo);
    static int propertyCount(const QMetaObject *mo);
    static int enumeratorCount(const QMetaObject *mo);
    static int constructorCount(const QMetaObject *mo);
    
    static QMetaMethod method(const QMetaObject *mo, int index);
    static QMetaProperty property(const QMetaObject *mo, int index);
    static QMetaEnum enumerator(const QMetaObject *mo, int index);
    static QMetaClassInfo classInfo(const QMetaObject *mo, int index);
    
    // Connection utilities
    static bool connect(const QObject *sender, int signal_index,
                       const QObject *receiver, int method_index,
                       const QMetaObject *, const int *argTypes,
                       Qt::ConnectionType type,
                       uint *connectionId,
                       QSlotObjectBase *slotObj,
                       bool isSingleShot);
    static bool disconnect(const QObject *sender, const char *signal,
                          const QObject *receiver, const char *method);
};
```

## 8. Q_OBJECT and Q_GADGET Macros

### Source: `qtbase/src/corelib/kernel/qtmetamacros.h`

### Q_OBJECT — Full Meta-Object Support

```cpp
#define Q_OBJECT
public:
    // Only ONE staticMetaObject per class (not per instance)
    static const QMetaObject staticMetaObject;
    
    // Virtual methods (overridden in derived class by moc)
    virtual const QMetaObject *metaObject() const override;
    virtual void *qt_metacast(const char *) override;
    virtual int qt_metacall(QMetaObject::Call, int, void **) override;
    
private:
    // Meta-object data helpers (generated by moc)
    static constexpr auto qt_create_metaobjectdata();
    static constexpr inline auto qt_staticMetaObjectContent;
    static constexpr inline auto qt_staticMetaObjectStaticContent;
    static constexpr inline auto qt_staticMetaObjectRelocatingContent;
```

### What MOC Generates

For a class `MyClass : public QObject { Q_OBJECT; public: Q_SIGNAL void foo(int); Q_SLOT void bar(); }`:

1. **`staticMetaObject`** — fully initialized static QMetaObject
2. **`metaObject()`** — returns `&staticMetaObject`
3. **`qt_metacast()`** — recursive className comparison
4. **`qt_metacall()`** — switch/case for method/property access
5. **`qt_staticMetaObjectContent`** — constexpr array with all data

### Q_GADGET — Lightweight Meta-Object

```cpp
#define Q_GADGET Q_GADGET_EXPORT()
```

Provides:
- `staticMetaObject` (static, constexpr)
- `Q_PROPERTY` support
- `Q_ENUM` / `Q_FLAG` support

Does NOT provide:
- Signals/slots
- `Q_INVOKABLE`
- `metaObject()`, `qt_metacast()`, `qt_metacall()`
- Parent/child system
- Timer API

## 9. QMetaType — Generic Type Registry

### Source Files
- `qtbase/src/corelib/kernel/qmetatype.h`
- `qtbase/src/corelib/kernel/qmetatype_p.h`

### QMetaTypeInterface — Type vtable

```cpp
struct QMetaTypeInterface {
    ushort revision = 2;
    ushort alignment = 0;
    uint size = 0;
    uint flags = 0;
    
    QBasicAtomicInt typeId;
    
    // Type identification
    const char *name = nullptr;
    const QMetaObject *( *metaObjectFn )() = nullptr;
    
    // Construction
    void (*defaultCtr)(const QMetaTypeInterface *, void *) = nullptr;
    void (*copyCtr)(const QMetaTypeInterface *, void *, const void *) = nullptr;
    void (*moveCtr)(const QMetaTypeInterface *, void *, void *) = nullptr;
    
    // Destruction
    void (*dtor)(const QMetaTypeInterface *, void *) = nullptr;
    
    // Comparison
    bool (*equals)(const QMetaTypeInterface *, const void *, const void *) = nullptr;
    bool (*lessThan)(const QMetaTypeInterface *, const void *, const void *) = nullptr;
    
    // Stream/debug
    void (*debugStream)(const QMetaTypeInterface *, QDebug &, const void *) = nullptr;
    void (*dataStreamOut)(const QMetaTypeInterface *, QDataStream &, const void *) = nullptr;
    void (*dataStreamIn)(const QMetaTypeInterface *, QDataStream &, void *) = nullptr;
};

// Revision 2 adds: dataStreamIn, debugStream, lessThan
// Size: 256 bytes
```

### QMetaType — Type Wrapper

```cpp
class Q_CORE_EXPORT QMetaType {
    const QMetaTypeInterface *d_ptr;  // Points to QMetaTypeInterface
    
public:
    // Identification
    int typeId() const;
    const char *name() const;
    qsizetype size() const;
    qsizetype alignment() const;
    uint flags() const;
    
    // Construction/Destruction
    void *create(void *destination = nullptr) const;
    void destroy() const;
    void *construct(void *placementPtr, const void *source) const;
    void destruct() const;
    
    // Comparison
    bool operator==(const QMetaType &) const;
    bool operator!=(const QMetaType &) const;
    bool lessThan(const QMetaType &other) const;
};
```

### Type Registration

```cpp
// For trivial types (built-in):
#define Q_DECLARE_METATYPE(T)  // For user-defined types
    struct Type { typedef T Type; };

// Runtime registration (for non-trivial types):
int qRegisterMetaType(const char *type_name);
```

### Queued Connection Type Requirements

For queued connections, argument types must be registered with `qRegisterMetaType()`. The system checks this via `queuedConnectionTypes()`.

## 10. Property System

### QMetaProperty — Property Introspection

```cpp
class QMetaProperty {
    const QMetaObject *mobj;
    Data {
        uint d[5] = {
            nameIndex,     // Index into stringdata
            metaType,      // MetaType index (or unresolved type)
            flags,         // Readable, Writable, Resettable, etc.
            notifyIndex,   // Index of notify signal
            revision       // API revision
        };
    };
    
public:
    bool read(const QObject *obj, QVariant *value) const;
    bool write(QObject *obj, const QVariant &value, bool narrow = true) const;
    bool notify(QObject *obj) const;
    
    QVariant designerScript(const QObject *obj) const;
};
```

### QProperty — Reactive Property with Bindings

```cpp
// qtbase/src/corelib/kernel/qproperty.h
template <typename T>
class QProperty : public QPropertyData<T> {
    T val;              // Current value
    QtPrivate::QPropertyBindingData d;  // Binding state
};
```

### QObjectCompatProperty — Property Inside QObject

```cpp
// Embedded in QObjectPrivate for objectName and similar
template <class Class, class T, auto Offset, auto Setter, auto Signal, auto Getter>
class QObjectCompatProperty {
    // Zero-overhead: embedded directly in QObject
    // Custom getter/setter with binding support
};
```

### QBindable<T> — Bindable Property Interface

```cpp
template <typename T>
class QBindable {
public:
    T &value();
    const T &value() const;
    void setValue(T &&value);
    QPropertyBinding<T> binding() const;
    void setBinding(QPropertyBinding<T> binding);
    
    QMetaObject::Connection connectNotifyValueChanged(
        std::function<void(QPrivateSignal)> slot) const;
};
```

## 11. Property Bindings

### QPropertyBinding<T> — Lazy Evaluation

```cpp
// qtbase/src/corelib/kernel/qpropertybinding.h
template <typename T>
class QPropertyBinding {
    // Internal state
    bool updating;              // Cycle detection
    bool hasStaticObserver;
    bool pendingNotify;
    const BindingFunctionVTable *vtable;
    
    // Dependencies
    ObserverArray inlineDependencyObservers;
    QPropertyObserverPointer firstObserver;
    
    // Target property reference
    QUntypedPropertyData *propertyDataPtr;
    
    // Source location (for debugging)
    QPropertyBindingSourceLocation location;
    
    // Error state
    QPropertyBindingError m_error;
    
    // Meta type
    QMetaType metaType;
};
```

### QBindingStorage — Global Binding Storage

```cpp
// qtbase/src/corelib/kernel/qbindingstorage.h
class QBindingStorage {
    QBindingStorageData *d;       // Lazy-allocated property → binding map
    QBindingStatus *bindingStatus;  // Thread-local computation status
};
```

## 12. Signal/Slot Internals

### QSlotObjectBase — Abstraction for Slot Functions

```cpp
class QSlotObjectBase : public QObject::AbstractControl {
    QAtomicInt m_ref;
    const ImplFn m_impl;  // Function pointer for polymorphic call
    
    // Operations:
    // - Destroy: delete that
    // - Call: func_type::call(signal_args, receiver, argv)
    // - Compare: check for UniqueConnection
};
```

### QCallableObject — Functor Slot

```cpp
template <typename Callable, typename Arguments, typename R>
class QCallableObject : public QSlotObjectBase {
    CompactStorage<Callable> storage;  // Stores the callable
    
    static void call(OpCallType signalArguments, QObject *r, void *a) {
        auto *obj = static_cast<QCallableObject*>(that);
        // Invoke callable with signal arguments
        obj->storage.get()(signalArguments, r, a);
    }
};
```

## 13. Dynamic Properties

### Storage in QObjectPrivate::ExtraData

```cpp
// Dynamic properties stored in parallel lists
class QObjectPrivate::ExtraData {
    QList<QByteArray> propertyNames;   // "myProp", "anotherProp"
    QList<QVariant> propertyValues;    // QVariant::fromValue(42)
};
```

### QObject::setProperty()

```cpp
bool QObject::setProperty(const char *name, const QVariant &value) {
    // 1. Check static properties first
    int idx = indexOfProperty(name);
    if (idx >= 0) {
        QMetaProperty prop = property(idx);
        return prop.write(this, value);
    }
    
    // 2. Dynamic property
    ExtraData *ed = ensureExtraData();
    int i = ed->propertyNames.indexOf(name);
    if (i >= 0) {
        ed->propertyValues[i] = value;
    } else {
        ed->propertyNames.append(name);
        ed->propertyValues.append(value);
    }
    return true;
}
```

## 14. Signal/Slot Connection Architecture Summary

```
┌─────────────────────────────────────────────────────────────────┐
│                        QObject Instance                          │
│                                                                  │
│  QObjectData              ConnectionData                         │
│  ├── children              ├── signalVector                     │
│  ├── parent                │   [0] ConnectionList               │
│  ├── threadData             │   [1] ConnectionList  ← signal 1  │
│  └── connections ──────►   │   [...                             │
│       senders              │                                     │
│       │                    │   SignalVector (over-aligned)      │
│       ├── Connection ───┐  │   ┌────────────────────┐          │
│       │         next◄───┼──┘   │  ConnectionList    │          │
│       │    prev◄────────┘       │  first→ Connection │          │
│       │    signal_index: 0      │  last→  Connection │          │
│       │    receiver: Widget     │                    │          │
│       │    connectionType: 2    └────────────────────┘          │
│       │    slotObj: QCallableObject                             │
│       └── Connection ───┐                                      │
│                    ...   │   ConnectionData for receiver        │
│                          │   ├── senders ← bidirectional list   │
│                          │   └── orphaned ← for cleanup        │
└─────────────────────────────────────────────────────────────────┘
```

## 15. Key Behavioral Details

### Signal Blocking

```cpp
void QObject::blockSignals(bool block) {
    QObjectPrivate *d = d_func();
    bool wasBlocked = d->blockSig;
    d->blockSig = block;
    if (block != wasBlocked) emit signalsBlocked(block);
}
```

When `blockSig` is true, `doActivate()` returns immediately without emitting.

### UniqueConnection

When `Qt::UniqueConnection` is used, `connect()` checks all existing connections for the same signal index + slot index pair. If found, returns false (no duplicate).

### Orphaned Connection Cleanup

When a sender or receiver is destroyed:
1. Connection is removed from lists
2. Connection is added to `orphaned` list
3. `cleanOrphanedConnections()` is called lazily (on next connect/disconnect)
4. This prevents use-after-free if a slot deletes the sender

### Connection ID

Each connection gets a unique `uint` ID. Connections can be tracked via `QMetaObject::Connection` wrapper, which holds a shared pointer to the connection. Disconnection invalidates the wrapper.
