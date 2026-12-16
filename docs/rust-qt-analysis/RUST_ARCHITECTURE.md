# Rust Architecture — Proposed Workspace Design

## 1. Design Principles

### 1.1 Primary Principles

1. **Rust is the implementation language** — core logic lives in Rust
2. **C++ is the compatibility interface** — public headers and wrappers are C++
3. **FFI boundary is explicit** — clearly defined C ABI boundary between Rust and C++
4. **No circular dependencies** — workspace crates form a DAG
5. **Platform abstraction is clean** — platform code isolated in dedicated crates
6. **Incremental implementation** — each crate can be built and tested independently

### 1.2 Principles for C++ Interoperability

1. **C++ compatibility layer is thin** — minimal C++ code, delegates to Rust
2. **No Rust code in public headers** — all Rust types behind opaque pointers
3. **C ABI is stable** — only C functions cross the boundary
4. **QObject requires C++ wrappers** — vtable inheritance cannot be done in Rust
5. **Value types can be Rust-native** — if layout matches, they work directly

## 2. Workspace Structure

```
qt-rust/                                      # New workspace root
├── Cargo.toml                                # Workspace definition
│
├── crates/                                   # All implementation crates
│   │
│   ├── qt-ffi/                               # FFI types and C ABI definitions
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs                        # C ABI boundary definitions
│   │       ├── c_types.rs                   # C-compatible types
│   │       └── string.rs                    # C string utilities
│   │
│   ├── qt-core/                              # Qt Core value types
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs                       # Core entry point
│   │       ├── string/                      # QString, QByteArray
│   │       │   ├── qstring.rs
│   │       │   ├── qbytearray.rs
│   │       │   └── qstringview.rs
│   │       ├── containers/                  # QList, QVector, QHash, QMap
│   │       │   ├── qlist.rs
│   │       │   ├── qvector.rs
│   │       │   ├── qhash.rs
│   │       │   └── qmap.rs
│   │       ├── variant/                     # QVariant
│   │       │   ├── qvariant.rs
│   │       │   └── qmetatype.rs
│   │       ├── time/                        # QDate, QTime, QDateTime
│   │       │   ├── qdate.rs
│   │       │   ├── qtime.rs
│   │       │   └── qdatetime.rs
│   │       ├── io/                          # QIODevice, QFile, QDir
│   │       │   ├── qiodevice.rs
│   │       │   ├── qfile.rs
│   │       │   └── qdir.rs
│   │       ├── json/                        # QJsonDocument, QJsonValue
│   │       │   ├── qjson.rs
│   │       │   └── qjsonvalue.rs
│   │       └── utils/                       # QDebug, QLoggingCategory
│   │           ├── qdebug.rs
│   │           └── qlogging.rs
│   │
│   ├── qt-meta/                              # Meta-type registration
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── registry.rs                  # Type registry
│   │       └── traits.rs                    # Trait definitions
│   │
│   ├── qt-object/                            # QObject and meta-object
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── qobject.rs                   # QObject implementation
│   │       ├── qmetatype.rs                 # QMetaType implementation
│   │       ├── qproperty.rs                 # QProperty, QBindable
│   │       └── connection.rs                # Signal/slot connections
│   │
│   ├── qt-event/                             # Event system
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── qevent.rs                    # QEvent types
│   │       ├── qcoreapplication.rs          # QCoreApplication
│   │       ├── qeventloop.rs                # QEventLoop
│   │       ├── qabstracteventdispatcher.rs  # Event dispatcher
│   │       └── qtimer.rs                    # QTimer
│   │
│   ├── qt-thread/                            # Threading primitives
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── qthread.rs                   # QThread
│   │       ├── qmutex.rs                    # QMutex, QReadWriteLock
│   │       ├── qatomic.rs                   # QAtomicInt
│   │       ├── qsemaphore.rs                # QSemaphore
│   │       ├── qwaitcondition.rs            # QWaitCondition
│   │       └── qthreadpool.rs               # QThreadPool
│   │
│   ├── qt-network/                           # Networking
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── qtcpsocket.rs
│   │       ├── qudpsocket.rs
│   │       ├── qnetworkaccessmanager.rs
│   │       └── qsslsocket.rs
│   │
│   ├── qt-gui/                               # GUI foundation
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── qguiapplication.rs
│   │       ├── qwindow.rs
│   │       ├── qscreen.rs
│   │       ├── qimage.rs
│   │       ├── qpixmap.rs
│   │       └── qfont.rs
│   │
│   ├── qt-painting/                          # Painting system
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── qpainter.rs
│   │       ├── qpaintengine.rs
│   │       └── qbackingstore.rs
│   │
│   ├── qt-widgets/                           # Widget framework
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── qwidget.rs
│   │       ├── qapplication.rs
│   │       ├── qlayout.rs
│   │       ├── qdialog.rs
│   │       ├── qpushbutton.rs
│   │       └── ... (other widgets)
│   │
│   ├── qt-platform/                          # Platform abstraction (QPA)
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── platform_integration.rs      # QPlatformIntegration trait
│   │       ├── platform_window.rs           # QPlatformWindow trait
│   │       ├── platform_backingstore.rs     # QPlatformBackingStore trait
│   │       ├── platform_clipboard.rs        # QPlatformClipboard trait
│   │       ├── platform_cursor.rs           # QPlatformCursor trait
│   │       └── platform_input.rs            # QPlatformInputContext trait
│   │
│   ├── qt-platform-xcb/                      # X11/XCB platform plugin
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── xcb_connection.rs
│   │       ├── xcb_window.rs
│   │       └── xcb_backingstore.rs
│   │
│   ├── qt-platform-wayland/                  # Wayland platform plugin
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── wayland_display.rs
│   │       ├── wayland_window.rs
│   │       └── wayland_backingstore.rs
│   │
│   ├── qt-platform-cocoa/                    # macOS Cocoa platform plugin
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── cocoa_app.rs
│   │       ├── cocoa_window.rs
│   │       └── cocoa_backingstore.rs
│   │
│   ├── qt-platform-windows/                  # Windows platform plugin
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── windows_message_loop.rs
│   │       ├── windows_window.rs
│   │       └── windows_backingstore.rs
│   │
│   ├── qt-quick/                             # Qt Quick (QML rendering)
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── lib.rs
│   │       ├── qquickitem.rs
│   │       ├── qquickwindow.rs
│   │       ├── qsgnode.rs
│   │       └── qsggeometry.rs
│   │
│   └── qt-quick3d/                           # Qt 3D
│       ├── Cargo.toml
│       └── src/
│           ├── lib.rs
│           ├── q3drenderer.rs
│           └── ...
│
├── cpp/                                      # C++ compatibility layer
│   ├── Cargo.toml                            # [lib] crate-type = ["cdylib", "staticlib"]
│   └── src/
│       ├── lib.rs                            # Re-exports from all crates
│       └── cxx_exports.rs                    # CXX bridge declarations
│
├── headers/                                  # Public C++ headers
│   ├── QtCore/
│   │   ├── qobject.h                         # Compatibility header
│   │   ├── qstring.h                         # Compatibility header
│   │   ├── qlist.h                           # Compatibility header
│   │   └── ...                               # All Qt Core public headers
│   ├── QtGui/
│   ├── QtWidgets/
│   └── ...
│
├── tools/                                    # Code generation tools
│   ├── qt-moc/                               # Rust implementation of moc
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── main.rs
│   │       ├── parser.rs
│   │       ├── generator.rs
│   │       └── preprocessor.rs
│   ├── qt-uic/                               # Rust implementation of uic
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── main.rs
│   │       ├── parser.rs
│   │       └── generator.rs
│   ├── qt-rcc/                               # Rust implementation of rcc
│   │   ├── Cargo.toml
│   │   └── src/
│   │       ├── main.rs
│   │       └── rcc.rs
│   └── qt-syncqt/                            # Rust implementation of syncqt
│       ├── Cargo.toml
│       └── src/
│           ├── main.rs
│           └── sync.rs
│
├── cmake/                                    # CMake integration
│   ├── Qt6CoreConfig.cmake.in
│   ├── Qt6GuiConfig.cmake.in
│   ├── Qt6WidgetsConfig.cmake.in
│   ├── QtTargets.cmake.in
│   └── QtPluginHelpers.cmake
│
├── tests/                                    # Compatibility tests
│   ├── api-tests/                            # API compatibility tests
│   │   └── CMakeLists.txt
│   ├── abi-tests/                            # ABI compatibility tests
│   │   └── CMakeLists.txt
│   └── runtime-tests/                        # Runtime behavior tests
│       └── CMakeLists.txt
│
├── CMakeLists.txt                            # Top-level CMake
└── README.md
```

## 3. Crate Dependencies

```mermaid
graph TD
    FFI["qt-ffi"]
    META["qt-meta"]
    CORE["qt-core"]
    OBJECT["qt-object"]
    EVENT["qt-event"]
    THREAD["qt-thread"]
    NETWORK["qt-network"]
    GUI["qt-gui"]
    PAINTING["qt-painting"]
    WIDGETS["qt-widgets"]
    PLATFORM["qt-platform"]
    PLATFORM_XCB["qt-platform-xcb"]
    PLATFORM_WAYLAND["qt-platform-wayland"]
    PLATFORM_COCOA["qt-platform-cocoa"]
    PLATFORM_WINDOWS["qt-platform-windows"]
    QUICK["qt-quick"]
    QUICK3D["qt-quick3d"]

    FFI → CORE
    META → CORE
    CORE → META
    OBJECT → CORE
    OBJECT → META
    EVENT → CORE
    EVENT → OBJECT
    EVENT → THREAD
    THREAD → CORE
    NETWORK → CORE
    NETWORK → THREAD
    GUI → CORE
    GUI → PLATFORM
    PAINTING → CORE
    PAINTING → GUI
    WIDGETS → CORE
    WIDGETS → GUI
    WIDGETS → PAINTING
    WIDGETS → EVENT
    PLATFORM → CORE
    PLATFORM_XCB → PLATFORM
    PLATFORM_WAYLAND → PLATFORM
    PLATFORM_COCOA → PLATFORM
    PLATFORM_WINDOWS → PLATFORM
    QUICK → CORE
    QUICK → GUI
    QUICK → EVENT
    QUICK → PAINTING
    QUICK3D → QUICK
    QUICK3D → GUI
```

## 4. Dependency Rules

### 4.1 No Circular Dependencies

- `qt-ffi` → depends on nothing (base crate)
- `qt-core` → depends on `qt-ffi`, `qt-meta`
- `qt-object` → depends on `qt-core`, `qt-meta`
- `qt-event` → depends on `qt-core`, `qt-object`, `qt-thread`
- `qt-gui` → depends on `qt-core`, `qt-platform`
- `qt-widgets` → depends on `qt-core`, `qt-gui`, `qt-event`
- `qt-quick` → depends on `qt-core`, `qt-gui`, `qt-event`, `qt-painting`
- Platform crates → depend only on `qt-platform` and their native library

### 4.2 Platform Independence

- `qt-platform` defines traits (pure Rust, no native dependencies)
- Platform-specific crates (`qt-platform-xcb`, etc.) depend on native libraries
- The trait system allows runtime plugin loading

### 4.3 FFI Boundary

The FFI boundary is defined in `qt-ffi`:

```rust
// qt-ffi/src/lib.rs
use std::os::raw::{c_char, c_int, c_uint, c_void};

#[repr(C)]
pub struct QObject {
    _private: [u8; 0],  // Opaque
}

#[repr(C)]
pub struct QString {
    _private: [u8; 0],  // Opaque
}

// C ABI functions
extern "C" {
    pub fn qobject_new(parent: *mut QObject) -> *mut QObject;
    pub fn qobject_delete(obj: *mut QObject);
    pub fn qstring_from_cstr(s: *const c_char) -> *mut QString;
    pub fn qstring_to_cstr(s: *const QString) -> *mut c_char;
}
```

## 5. C++ Compatibility Layer

### 5.1 C++ Headers

Public headers live in `headers/` and are C++ files:

```cpp
// headers/QtCore/qobject.h
#ifndef QOBJECT_H
#define QOBJECT_H

#include <qt-ffi/qobject_ffi.h>

class QObject {
    // Opaque pointer to Rust implementation
    void *d_ptr;
    
    QObject(void *d);  // Internal constructor
    
public:
    // Public API
    QObject(QObject *parent = nullptr);
    virtual ~QObject();
    
    const QMetaObject *metaObject() const;
    void *qt_metacast(const char *);
    int qt_metacall(QMetaObject::Call, int, void **);
    
    template <typename T>
    QMetaObject::Connection connect(
        const typename QtPriv::SignalSignature<T>::type *signal,
        typename QtPriv::SlotObject<T>::Type slot,
        const typename QtPriv::ConnectionTypeHelper<T>::type &type) const;
    
    // Q_OBJECT macro expansion
    Q_OBJECT
    
private:
    QObjectPrivate *d_func() const {
        return reinterpret_cast<ObjectPrivate *>(d_ptr);
    }
};
```

### 5.2 C++ Wrappers for QObject

For QObject-derived classes, we need thin C++ wrappers:

```cpp
// headers/QtWidgets/qpushbutton.h
class QPushButton : public QPushButtonBase {  // QPushButtonBase = QObject wrapper
public:
    QPushButton(QWidget *parent = nullptr);
    ~QPushButton() override;
    
    void setText(const QString &text);
    QString text() const;
    
protected:
    void clicked() override;  // Override virtual, call Rust
};
```

## 6. QML/Qt Quick Architecture

### 6.1 QML Engine in Rust

The QML engine must be implemented in Rust (or wrapped from existing):

```rust
// qt-quick/src/qqmlengine.rs
pub struct QQmlEngine {
    engine: QV4Engine,         // JS engine implementation
    context: QQmlContext,      // Context hierarchy
    type_registry: TypeRegistry, // Registered QML types
}

pub struct QQmlComponent {
    engine: *mut QQmlEngine,
    compilation_unit: CompiledUnit,
}
```

### 6.2 Scene Graph in Rust

The scene graph rendering pipeline:

```rust
// qt-quick/src/qsgrenderloop.rs
pub struct QSGRenderLoop {
    render_context: RenderContext,  // RHI-based rendering
    scene_graph: SceneGraph,        // QSGNode tree management
    batch_renderer: BatchRenderer,  // Batching and draw call optimization
}

pub struct SceneGraph {
    root: Rc<RefCell<QSGNode>>,     // Root node (Rc for shared ownership)
    dirty_nodes: Vec<QSGNode>,      // Dirty node tracking
}
```

### 6.3 RHI Integration

Qt's RHI provides a unified rendering API. The Rust implementation can use:

```rust
// qt-gui/src/rhi/
pub enum RhiBackend {
    Vulkan,
    Metal,
    D3D12,
    D3D11,
    OpenGL,
    WebGPU,
    Null,
}

pub struct QRhi {
    backend: RhiBackend,
    surface: *mut QSurface,
    // Platform-specific renderer
    renderer: Box<dyn RhiRenderer>,
}
```

## 7. Error Handling Across FFI

### 7.1 Error Strategy

C and C++ use exceptions; Rust uses `Result<T, E>`. The FFI boundary must handle this:

```rust
// Strategy: Never let Rust panics cross FFI
// All Rust functions that cross FFI are #[no_mangle] and catch panics

#[no_mangle]
pub extern "C" fn qobject_connect(
    sender: *const QObject,
    signal: *const c_char,
    receiver: *const QObject,
    slot: *const c_char,
    connection_type: c_int,
) -> *mut c_void {
    std::panic::catch_unwind(|| {
        // Actual implementation
        // Returns result::unwrap_or_else(|e| handle panic)
    }).unwrap_or(ptr::null_mut())
}
```

### 7.2 Error Return Convention

```rust
// Use 0/null for failure, non-null for success
// Or use out-parameters for error codes
#[repr(C)]
pub struct QtError {
    code: c_int,
    message: *mut c_char,  // Caller must free with q_free
}
```

## 8. Memory Management

### 8.1 QObject Lifetime

QObject uses parent-based ownership. In Rust:

```rust
pub struct QObject {
    // Use Rc<RefCell<QObjectInner>> for parent-child
    // But this doesn't work across FFI boundaries
    // So: raw pointer with ref counting
    inner: Arc<QObjectInner>,  // Arc for thread-safe sharing
    parent: Weak<QObjectInner>, // Weak for parent (no cycle)
    children: Vec<Weak<QObjectInner>>, // Weak to avoid cycles
}
```

### 8.2 QString Lifetime

QString is often passed by value. For FFI:

```rust
// Option 1: Opaque pointer with reference counting
struct QStringFfi {
    _private: [u8; 0],
}

// Option 2: Transfer-of-ownership pattern
// C++ creates QString, passes to Rust
// Rust stores as Arc<QString>
// C++ passes back, Rust decrements ref count
```

### 8.3 Value Types

Value types (QSize, QPoint, QColor) can be passed by value:

```rust
#[repr(C)]
pub struct QSize {
    width: c_int,
    height: c_int,
}

#[repr(C)]
pub struct QPoint {
    x: c_int,
    y: c_int,
}
```

## 9. Thread Safety

### 9.1 Thread-Affine Objects

QObject has thread affinity. Rust must respect this:

```rust
pub struct QObject {
    thread_id: pthread_t,  // Thread that owns this object
    inner: Arc<Mutex<QObjectInner>>,  // Mutex-protected inner data
}

// All QObject operations check thread affinity
fn check_thread_affinity(&self) {
    assert_eq!(pthread_self(), self.thread_id, 
               "QObject accessed from wrong thread");
}
```

### 9.2 Thread-Safe Types

Types that cross threads (QVariant, QString, containers) need to be Send + Sync:

```rust
pub struct QString {
    data: Arc<QStringData>,  // Arc for shared ownership across threads
}

pub struct QVariant {
    data: Arc<QVariantData>,
    type_id: QMetaTypeId,
}
```

## 10. Testing Strategy Per Crate

| Crate | Unit Tests | Integration Tests | FFI Tests |
|-------|-----------|-------------------|-----------|
| qt-ffi | ✓ (types) | — | — |
| qt-core | ✓ | ✓ (string ops) | ✓ (FFI boundary) |
| qt-meta | ✓ (registry) | ✓ (type lookup) | ✓ (registration) |
| qt-object | ✓ | ✓ (signals/slots) | ✓ (QObject FFI) |
| qt-event | ✓ | ✓ (event loop) | ✓ (event posting) |
| qt-thread | ✓ | ✓ (mutex, thread) | ✓ (atomic ops) |
| qt-network | ✓ | ✓ (socket ops) | — |
| qt-gui | ✓ | ✓ (painting) | ✓ (QImage FFI) |
| qt-widgets | ✓ | ✓ (widget lifecycle) | — |
| qt-platform | ✓ (trait tests) | — | — |
| qt-platform-* | — | ✓ (platform tests) | — |
| qt-quick | ✓ | ✓ (scene graph) | ✓ (QQuickItem FFI) |

## 11. Build Integration

### 11.1 CMake Integration

```cmake
# CMakeLists.txt
cmake_minimum_required(VERSION 3.16)
project(QtRust LANGUAGES C CXX)

# Find Rust toolchain
find_package(Rust REQUIRED)

# Build Rust crates
rust_crate(qt_core TYPE LIBRARY
    SRCS crates/qt-core/src/lib.rs
    DEPS qt_ffi qt_meta
)

rust_crate(qt_object TYPE LIBRARY
    SRCS crates/qt-object/src/lib.rs
    DEPS qt_core qt_meta
)

# Link C++ compatibility layer
add_library(Qt6Core STATIC
    cpp/src/lib.rs
    headers/QtCore/qobject.cpp
    headers/QtCore/qstring.cpp
)
target_link_libraries(Qt6Core PRIVATE qt_core qt_object)
```

### 11.2 Native Dependencies

```rust
// Cargo.toml for qt-platform-xcb
[dependencies]
qt-platform = { path = "../qt-platform" }
xcb = "0.10"  # Rust XCB bindings
```

## 12. Implementation Phases

### Phase 1: Foundation
- qt-ffi, qt-core (value types), qt-meta
- C++ compatibility headers for value types
- Basic FFI tests

### Phase 2: Object Model
- qt-object (QObject), qt-event (event loop), qt-thread
- C++ QObject wrapper
- Signal/slot FFI tests

### Phase 3: GUI Foundation
- qt-gui, qt-painting
- Platform abstraction traits
- First platform plugin (offscreen or minimal)

### Phase 4: Widgets
- qt-widgets
- Widget FFI tests
- Style system

### Phase 5: QML/Quick
- qt-quick (QML engine + Quick)
- Scene graph rendering
- QML type registration

### Phase 6: Domain Modules
- qt-3d, qt-multimedia, qt-location, etc.
- As demand requires
