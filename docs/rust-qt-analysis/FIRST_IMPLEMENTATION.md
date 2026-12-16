# First Implementation — Proof of Concept Specification

## 1. Recommended First Implementation

### Choice: QObject + Basic Signal/Slot + Property System

**NOT** a simple "Hello World" type of proof of concept. The first implementation must validate:
1. The C++/Rust interoperability architecture
2. The FFI boundary design
3. QObject's core behavioral compatibility
4. Signal/slot connection mechanism
5. Property introspection and invocation

This is chosen because:
- QObject is the foundation of ALL Qt functionality
- Signal/slot is Qt's unique feature with no Rust equivalent
- Property system integrates with QML
- If QObject works, everything else follows
- If QObject doesn't work, nothing works

### Why Not Start with QString or a Value Type?

Starting with QString validates string handling but:
- Doesn't test the FFI architecture for object types
- Doesn't validate QObject wrapper design
- Doesn't exercise signal/slot mechanism
- Doesn't test threading/affinity

### Why Not Start with QML Engine?

Starting with QML is too risky:
- JS engine is extremely complex
- Depends on QObject being correct
- If QML fails, there's no fallback
- No way to test incrementally

## 2. Proof of Concept Scope

### In Scope

The PoC implements:

| Component | Description |
|-----------|-------------|
| **QObject** | Construction, destruction, parenting |
| **QMetaObject** | Static metadata for a test class |
| **Signals** | Custom signal definition |
| **Slots** | Member function slots |
| **Connect** | Direct connection type |
| **Disconnect** | Breaking connections |
| **Q_PROPERTY** | Property get/set/notify |
| **C++ Wrapper** | Thin C++ class wrapping Rust QObject |
| **FFI Functions** | C ABI boundary functions |
| **C++ Test App** | Simple Qt app using signals/slots |

### Out of Scope

These are deliberately excluded from the PoC:
- Queued connections (threading complexity)
- Blocking queued connections
- Single-shot connections
- Unique connection deduplication
- Dynamic properties
- Property bindings (QPropertyBinding)
- QML integration
- String types (use std::string for PoC)
- Container types
- Threading
- Event system
- GUI
- Network

## 3. PoC Test Application

The PoC includes a minimal C++ application that exercises all implemented functionality:

```cpp
// poc_test.cpp — Compiles with ORIGINAL Qt, also with Rust Qt

#include <QObject>
#include <QString>
#include <QDebug>

// Test class using Q_OBJECT
class Counter : public QObject {
    Q_OBJECT
    Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)
    
public:
    explicit Counter(QObject *parent = nullptr) : QObject(parent), m_value(0) {}
    
    int value() const { return m_value; }
    
    void setValue(int v) {
        if (m_value != v) {
            m_value = v;
            emit valueChanged(v);
        }
    }
    
    void increment() {
        setValue(m_value + 1);
    }
    
    void reset() {
        setValue(0);
    }
    
    // Custom slot
    void add(int delta) {
        setValue(m_value + delta);
    }

signals:
    void valueChanged(int newValue);
    
private:
    int m_value;
};

// Test class with multiple connections
class Logger : public QObject {
    Q_OBJECT
    
public slots:
    void logValue(int value) {
        qDebug() << "Value changed to:" << value;
        m_logs.append(value);
    }
    
    void logReset() {
        qDebug() << "Counter was reset";
    }
    
    const QVector<int> &logs() const { return m_logs; }
    
private:
    QVector<int> m_logs;
};

int main(int argc, char *argv[]) {
    // 1. QObject construction and destruction
    Counter counter(nullptr);
    Logger logger;
    
    // 2. Direct signal/slot connection
    QObject::connect(&counter, &Counter::valueChanged, &logger, &Logger::logValue);
    
    // 3. Multiple connections to same signal
    QObject::connect(&counter, &Counter::valueChanged, &logger, &Logger::logValue);
    
    // 4. Signal emission
    counter.increment();  // Should emit valueChanged(1)
    counter.increment();  // Should emit valueChanged(2)
    
    // 5. Property access
    int current = counter.value();  // Should be 2
    QMetaProperty prop = counter.metaObject()->property(
        counter.metaObject()->indexOfProperty("value")
    );
    QVariant pv = prop.read(&counter);
    
    // 6. Disconnect
    QObject::disconnect(&counter, &Counter::valueChanged, &logger, &Logger::logValue);
    
    // 7. After disconnect, no more logs
    counter.increment();  // Should NOT emit (disconnected)
    
    // 8. Parent-child relationship
    Counter childCounter(&counter);  // childCounter owned by counter
    QObject *parent = childCounter.parent();  // Should be &counter
    
    // 9. Property via meta-object
    prop.write(&counter, QVariant(42));  // Should call setValue(42)
    
    // Verification
    qDebug() << "Logs:" << logger.logs();  // Should be [1, 2] (not 3, disconnected)
    qDebug() << "Value:" << counter.value();  // Should be 42
    
    return 0;  // Exit 0 = success
}
```

### Expected Output

With both original Qt and Rust Qt (if compatible):
```
Value changed to: 1
Value changed to: 2
Logs: (1, 2)
Value: 42
```

## 4. Implementation Steps

### Step 1: Define C FFI Boundary

```rust
// qt-object/src/ffi.rs

#[repr(C)]
pub struct QObject {
    _private: [u8; 0],  // Opaque
}

#[repr(C)]
pub struct QMetaObject {
    _private: [u8; 0],  // Opaque
}

// Creation/destruction
extern "C" {
    pub fn qobject_new(parent: *mut QObject) -> *mut QObject;
    pub fn qobject_delete(obj: *mut QObject);
    pub fn qobject_parent(obj: *mut QObject, parent: *mut QObject);
}

// Meta-object
extern "C" {
    pub fn qobject_meta_object(obj: *const QObject) -> *const QMetaObject;
}

// Connection
extern "C" {
    pub type QMetaObjectConnection;
    pub fn qobject_connect(
        sender: *const QObject,
        signal_index: c_int,
        receiver: *const QObject,
        method_index: c_int,
        connection_type: c_int,  // 0=auto, 1=direct, 2=queued, 3=blocking
    ) -> QMetaObjectConnection;
    pub fn qobject_disconnect(connection: QMetaObjectConnection) -> c_int;
}

// Property
extern "C" {
    pub fn qmeta_property_count(mo: *const QMetaObject) -> c_int;
    pub fn qmeta_property_index(mo: *const QMetaObject, name: *const c_char) -> c_int;
    pub fn qobject_property(obj: *const QObject, index: c_int) -> *mut c_void;
    pub fn qobject_set_property(obj: *mut QObject, name: *const c_char, value: *const c_void) -> c_int;
}
```

### Step 2: Implement QObject Core

```rust
// qt-object/src/qobject.rs

use std::sync::{Arc, Mutex, Weak};

pub struct QObjectInner {
    parent: Option<Weak<QObjectInner>>,
    children: Vec<Arc<Mutex<QObjectInner>>>,
    meta_object: *const QMetaObjectData,
    connections: Vec<Connection>,  // signal_index → Vec<SlotTarget>
    properties: Vec<PropertyData>,
    blocked: bool,
}

pub struct QObject {
    inner: Arc<Mutex<QObjectInner>>,
}

impl QObject {
    pub fn new(parent: Option<&QObject>) -> Self {
        let inner = Arc::new(Mutex::new(QObjectInner {
            parent: parent.map(|p| Arc::downgrade(&p.inner)),
            children: Vec::new(),
            meta_object: std::ptr::null(),
            connections: Vec::new(),
            properties: Vec::new(),
            blocked: false,
        }));
        
        if let Some(parent) = parent {
            parent.inner.lock().unwrap().children.push(inner.clone());
        }
        
        QObject { inner }
    }
    
    pub fn emit_signal(&self, signal_index: usize, args: &[QVariant]) {
        let inner = self.inner.lock().unwrap();
        if inner.blocked { return; }
        
        if let Some(targets) = inner.connections.get(signal_index) {
            for target in targets {
                match &target.receiver {
                    Some(receiver) => {
                        // Direct call
                        receiver.call_slot(target.method_index, args);
                    }
                    None => {
                        // Static function
                        target.static_function(args);
                    }
                }
            }
        }
    }
    
    pub fn connect(
        &self,
        signal_index: usize,
        receiver: &QObject,
        method_index: usize,
    ) -> Connection {
        let mut inner = self.inner.lock().unwrap();
        let connection = Connection {
            signal_index,
            receiver: Some(Arc::clone(&receiver.inner)),
            method_index,
            connection_type: ConnectionType::Direct,
        };
        inner.connections
            .entry(signal_index)
            .or_default()
            .push(connection);
        connection
    }
    
    pub fn disconnect(&self, connection: &Connection) {
        let mut inner = self.inner.lock().unwrap();
        if let Some(signals) = inner.connections.get_mut(connection.signal_index) {
            signals.retain(|c| c != connection);
        }
    }
}
```

### Step 3: Implement C++ Wrapper

```cpp
// cpp/src/qobject_wrapper.h

class QObject {
    void *d_ptr;  // Points to Rust QObject
    
public:
    QObject(QObject *parent = nullptr);
    virtual ~QObject();
    
    virtual const QMetaObject *metaObject() const;
    void *qt_metacast(const char *);
    int qt_metacall(QMetaObject::Call, int, void **);
    
    void connect(QObject *sender, int signalIdx,
                 QObject *receiver, int methodIdx);
    static bool disconnect(void *connection);
    
    QObject *parent() const;
    void setParent(QObject *parent);
    QList<QObject *> children() const;
    
protected:
    QObject(void *d) : d_ptr(d) {}  // For subclasses
    QObjectPrivate *d_func() { return reinterpret_cast<ObjectPrivate *>(d_ptr); }
};

// Subclass example:
class Counter : public QObject {
    Q_OBJECT  // This macro expands to Rust-compatible declarations
    
public:
    Counter(QObject *parent = nullptr) : QObject(parent) {}
    
    Q_SLOT void add(int delta);
    
Q_SIGNALS:
    void valueChanged(int newValue);
    
private:
    int m_value = 0;
};
```

### Step 4: Implement C++ Compatibility Headers

```cpp
// headers/QtCore/qobject.h (PoC version)

#ifndef QOBJECT_H
#define QOBJECT_H

#include <qt-rust/qobject_ffi.h>
#include <qt-rust/qvariant_ffi.h>
#include <vector>
#include <cstddef>

// Forward declarations
class QObject;
struct QMetaObject;

// QMetaObject::Call enum
namespace QtMeta {
    enum Call { InvokeMetaMethod, ReadProperty, WriteProperty, ResetProperty };
}

// QObject base class (C++ wrapper)
class Q_CORE_EXPORT QObject {
    void *d_ptr;
    
public:
    explicit QObject(QObject *parent = nullptr);
    virtual ~QObject();
    
    // Meta-object
    virtual const QMetaObject *metaObject() const;
    virtual void *qt_metacast(const char *);
    virtual int qt_metacall(QMetaObject::Call, int, void **);
    
    // Connection
    template <typename SignalSig, typename SlotSig>
    static typename QtPrivate::ConnectionType<SignalSig, SlotSig>::type
    connect(SignalSig sender, const SignalSig &signal,
            SlotSig receiver, const SlotSig &slot);
    
    static bool disconnect(const typename QtPrivate::ConnectionType<...>::type &conn);
    
    // Parenting
    QObject *parent() const;
    void setParent(QObject *parent);
    QList<QObject *> children() const;
    
    // Properties
    bool setProperty(const char *name, const QVariant &value);
    QVariant property(const char *name) const;
    
    // Signal blocking
    bool signalsBlocked() const;
    void blockSignals(bool b);
    
    // Lifetime
    void deleteLater();
    
    bool isNull() const { return d_ptr == nullptr; }
    
protected:
    QObject(void *d) : d_ptr(d) {}
    
private:
    QObjectPrivate *d_func() const;
    const QObjectPrivate *d_func() const;
};

// Q_OBJECT macro expansion
#define Q_OBJECT \
public: \
    static const QMetaObject staticMetaObject; \
    virtual const QMetaObject *metaObject() const override; \
    virtual void *qt_metacast(const char *) override; \
    virtual int qt_metacall(QMetaObject::Call, int, void **) override; \
\
private: \
    Q_DECL_OVERRIDE_PRIVATE_SLOT \
    static void qt_static_metacall(QObject *, QMetaObject::Call, int, void **); \
    struct QMetaObjectExtraData { \
        QStaticRelativeData qtdata; \
        void *qt4data; \
        QBindingStorage bindingStorage; \
    }; \
    QMetaObjectExtraData *extraData() const { return d_func()->extraData; }

#endif // QOBJECT_H
```

### Step 5: Build and Test

```bash
# Build Rust implementation
cd qt-rust
cargo build --release

# Compile test app with original Qt (reference)
g++ -o poc_original poc_test.cpp -lQt6Core

# Compile test app with Rust Qt
g++ -o poc_rust poc_test.cpp \
    -I./headers \
    -L./target/release \
    -lQt6RustCore \
    -Wl,-rpath,./target/release

# Run both and compare output
./poc_original
./poc_rust

# Expected: identical output
```

## 5. Success Criteria

The PoC is successful if ALL of the following are true:

| # | Criterion | Verification |
|---|-----------|-------------|
| 1 | C++ test app compiles with Rust Qt headers | `g++ poc_test.cpp -lQt6RustCore` succeeds |
| 2 | Signals are emitted when called | `valueChanged(1)` and `valueChanged(2)` emitted |
| 3 | Slots are called when signals fire | `logger.logs()` contains `[1, 2]` |
| 4 | Disconnect stops signal delivery | After disconnect, third increment produces no log |
| 5 | Parent-child relationship works | `childCounter.parent()` returns `&counter` |
| 6 | Properties work via meta-object | `prop.read()` and `prop.write()` succeed |
| 7 | QObject construction/destruction is leak-free | Valgrind reports no leaks |
| 8 | QObject destruction cleans up connections | No dangling function pointers |

## 6. Expected Challenges

### Challenge 1: Signal Index Mapping

The C++ side uses signal names (resolved by moc), but Rust uses integer indices. The wrapper must correctly translate.

**Solution:** C++ headers use signal signatures (pointer to signal function), resolve index at compile time via `&Counter::valueChanged`.

### Challenge 2: Slot Argument Passing

Slots receive `void **argv`. Rust needs to know the types and convert properly.

**Solution:** Use QMetaType's type information to construct/destroy arguments on the stack.

### Challenge 3: Virtual Method Dispatch

C++ virtual methods on QObject must call into Rust.

**Solution:** C++ wrapper's virtual methods call FFI functions that execute Rust code.

### Challenge 4: Connection Lifetime

When a receiver is destroyed, all its connections must be invalidated.

**Solution:** Use `Weak` references in Rust for receivers. Check `Weak::upgrade()` before calling.

## 7. Artifacts Produced by PoC

After completion, the PoC produces:

1. **Working QObject implementation in Rust** — basic, but functional
2. **C++ wrapper class** — thin, delegates to Rust
3. **FFI boundary functions** — C ABI, tested
4. **C++ test application** — compiles with both original and Rust Qt
5. **Proof that the architecture works** — core assumption validated
6. **Identification of remaining challenges** — queued connections, threading, etc.

## 8. What the PoC Does NOT Prove

| Not Proven By PoC | Why |
|-------------------|-----|
| Queued connections | No threading in PoC |
| Performance | Minimal test, not benchmarked |
| QString compatibility | std::string used in PoC |
| Container types | Not used in PoC |
| Property bindings | Only basic get/set tested |
| QML integration | No QML engine in PoC |
| Platform rendering | No GUI in PoC |
| Dynamic properties | Fixed properties only |

## 9. Next Steps After PoC

Once PoC is successful:

1. **Expand QObject** — queued connections, single-shot, unique connections
2. **Add QString** — replace std::string with QString
3. **Implement event loop** — QTimer, QCoreApplication::exec()
4. **Add QThread** — threading with proper affinity
5. **Build QTimer test** — independent test of event loop
6. **Build simple GUI test** — QWidget with button that increments counter

## 10. Alternative PoC Approaches (Rejected)

### Alternative 1: QString Only

**Rejected because:** Doesn't test the core architecture (QObject, FFI for objects, signals/slots). String handling is a side concern.

### Alternative 2: Full Qt Application

**Rejected because:** Too large for a PoC. If something fails, it's hard to diagnose which part.

### Alternative 3: QML Engine First

**Rejected because:** JS engine is too complex. If it fails, there's no way to fall back. QObject must work first.

### Alternative 4: Cargo Crate Only (No C++)

**Rejected because:** The goal is C++ compatibility. A pure Rust crate proves nothing about C++ interoperability.
