# Migration Roadmap — Incremental Implementation Plan

## 1. Overall Strategy

The implementation follows a **dependency-driven incremental approach**:
- Start with the foundational crate (qt-core)
- Build upward through the dependency tree
- Each milestone produces a buildable, testable subsystem
- C++ compatibility layer is developed alongside

### Critical Path

```
qt-ffi → qt-core → qt-meta → qt-object → qt-event → qt-thread
    ↓                              ↓
qt-network                   qt-gui → qt-platform
                                                    ↓
                                             qt-widgets
```

## 2. Milestone 1: Foundation Types

**Goal:** Implement Qt Core value types with full source compatibility for basic operations.

### Components to Implement

| Component | Status | Effort |
|-----------|--------|--------|
| `qt-ffi` crate | Start | Low |
| `QString` | Start | High |
| `QByteArray` | Start | Medium |
| `QStringView` | Start | Medium |
| `QVariant` (basic) | Start | High |
| `QMetaType` registry (basic) | Start | High |

### Dependencies
- None (foundation crate)

### Required Rust Crates
- `hashbrown` (for QMetaType registry)

### C++ Compatibility Work
- Create C++ headers for QString, QByteArray, QVariant
- FFI functions: `qstring_new()`, `qstring_delete()`, `qstring_from_cstr()`, `qstring_to_cstr()`
- `QByteArray` FFI functions

### Testing Strategy
- API tests: verify QString operations match Qt behavior
- FFI tests: verify C++ can create/destroy QStrings
- Unit tests: QString UTF-16 encoding/decoding
- Differential tests: compare QString behavior against original Qt

### Risks
- QString encoding complexity (surrogate pairs)
- QStringView zero-copy semantics
- QVariant internal representation matching

### What Becomes Usable After Completion
- String manipulation in Qt applications
- Basic QVariant usage
- Meta-type registration for simple types

## 3. Milestone 2: QObject and Meta-Object System

**Goal:** Implement QObject with signals/slots, parenting, and property system.

### Components to Implement

| Component | Status | Effort |
|-----------|--------|--------|
| QObject core | Start | Very High |
| QMetaObject metadata | Start | High |
| Signal/slot connections | Start | Very High |
| QMetaType registry (full) | Continue | High |
| QProperty | Start | High |
| Dynamic properties | Start | Medium |

### Dependencies
- Milestone 1 (QString, QVariant)

### C++ Compatibility Work
- QObject C++ wrapper with vtable-compatible layout
- Q_OBJECT macro expansion in C++ headers
- Signal/slot connection FFI

### Testing Strategy
- QObject lifecycle tests (construction/destruction)
- Signal/slot connection tests (direct, queued, blocking queued)
- Parenting tests (child events, automatic deletion)
- Property tests (get/set/notify)
- Meta-type registration tests

### Risks
- QObject vtable layout compatibility
- Queued connection event posting
- Threading: thread affinity and cross-thread signals
- Signal blocking (blockSignals)
- Unique connection deduplication

### What Becomes Usable After Completion
- QObject-based classes can use signals/slots
- Property bindings work (basic)
- Parent-child lifetime management
- Dynamic property system

## 4. Milestone 3: Event System and Threading

**Goal:** Implement Qt's event loop, timer system, and threading primitives.

### Components to Implement

| Component | Status | Effort |
|-----------|--------|--------|
| QEvent and event types | Start | High |
| QCoreApplication | Start | High |
| QEventLoop | Start | High |
| QTimer | Start | Medium |
| QMutex/QReadWriteLock | Start | Medium |
| QThread | Start | High |
| QAtomic operations | Start | Medium |
| QSemaphore/QWaitCondition | Start | Medium |

### Dependencies
- Milestone 2 (QObject, event loop foundation)

### Required Rust Crates
- `parking_lot` (mutex, rwlock, condvar)
- `mio` (event dispatching for socket notifiers)

### C++ Compatibility Work
- QCoreApplication FFI
- Event posting FFI (`qcoreapplication_post_event()`)
- Timer FFI (`qtimer_start()`, `qtimer_stop()`)
- Threading FFI (`qthread_start()`, `qmutex_lock()`, etc.)

### Testing Strategy
- Event loop tests (exec, processEvents, exit)
- Timer tests (precise, coarse, very coarse timers)
- Event posting tests (sendEvent, postEvent, priority ordering)
- Mutex tests (deadlock detection, recursive mutex)
- Thread tests (start, stop, join, event loop in thread)
- Event filter tests

### Risks
- Event loop integration with native event loops (GLib on Linux)
- Event dispatcher plugin architecture
- Nested event loops (QDialog exec creates nested loop)
- Deferred deletion (deleteLater)
- Cross-thread event posting

### What Becomes Usable After Completion
- Qt event loop works (can run GUI applications)
- Timers work
- Basic threading with mutex protection
- Event-based I/O (QSocketNotifier)

## 5. Milestone 4: Network Module

**Goal:** Implement Qt Network with TCP, UDP, HTTP client, and TLS.

### Components to Implement

| Component | Status | Effort |
|-----------|--------|--------|
| QAbstractSocket (base) | Start | High |
| QTcpSocket | Start | High |
| QUdpSocket | Start | Medium |
| QTcpServer | Start | High |
| QNetworkAccessManager | Start | Very High |
| QNetworkRequest | Start | Medium |
| QNetworkReply | Start | High |
| QSslSocket | Start | Very High |

### Dependencies
- Milestone 3 (event loop, threading)

### Required Rust Crates
- `mio` (non-blocking I/O)
- `rustls` (TLS)
- `url` (URL parsing)

### C++ Compatibility Work
- Socket FFI functions
- Network access manager FFI
- SSL/TLS FFI

### Testing Strategy
- TCP echo server/client tests
- UDP broadcast tests
- HTTP GET/POST tests
- TLS handshake tests
- SSL certificate verification tests
- Proxy support tests

### Risks
- QNetworkAccessManager's complex state machine
- SSL certificate handling (OpenSSL integration)
- Chunked encoding
- HTTP/2 support (if required)

### What Becomes Usable After Completion
- TCP/UDP networking
- Basic HTTP client
- TLS-encrypted connections
- Asynchronous network operations

## 6. Milestone 5: GUI Foundation

**Goal:** Implement Qt GUI without platform rendering (offscreen).

### Components to Implement

| Component | Status | Effort |
|-----------|--------|--------|
| QGuiApplication | Start | High |
| QWindow (offscreen) | Start | High |
| QScreen | Start | Medium |
| QImage | Start | Very High |
| QPixmap (offscreen) | Start | High |
| QPainter (raster) | Start | Very High |
| QFont (basic) | Start | High |
| QPalette | Start | Low |

### Dependencies
- Milestone 3 (event loop)

### Platform Abstraction
- `qt-platform` crate with trait definitions
- `qt-platform-offscreen` — offscreen platform plugin (for testing)
- `qt-platform-xcb` — XCB plugin (production on Linux)

### C++ Compatibility Work
- QGuiApplication FFI
- QWindow FFI
- QImage FFI (pixel access)
- QPainter FFI

### Testing Strategy
- QImage pixel manipulation tests
- QPainter drawing tests (lines, rects, circles, paths)
- Font metrics tests
- Color conversion tests
- Offscreen rendering pixel comparison tests

### Risks
- QImage format conversion (30+ formats)
- QPainter composition modes (20+ modes)
- Font rendering quality matching
- Pixel-identical output for regression tests

### What Becomes Usable After Completion
- Basic 2D rendering
- Image loading/saving (PNG, JPEG)
- Font rendering
- Non-GUI Qt applications work

## 7. Milestone 6: Widgets

**Goal:** Implement Qt Widgets for traditional desktop applications.

### Components to Implement

| Component | Status | Effort |
|-----------|--------|--------|
| QWidget (base) | Start | Very High |
| QApplication | Start | High |
| Basic widgets (QPushButton, QLabel, QLineEdit) | Start | Very High |
| Layouts (QHBoxLayout, QVBoxLayout, QGridLayout) | Start | High |
| Dialogs (QDialog, QMessageBox, QFileDialog) | Start | High |
| Styles (Fusion style) | Start | High |
| Model/View (QAbstractItemView, QStandardItemModel) | Start | Very High |

### Dependencies
- Milestone 5 (GUI, platform abstraction)
- Milestone 4 (network for QNetworkReply in file dialogs)

### C++ Compatibility Work
- QWidget C++ wrapper with vtable
- QApplication FFI
- All widget FFI functions

### Testing Strategy
- Widget creation and destruction
- Layout algorithm tests
- Widget event handling (mouse, keyboard)
- Dialog tests (modal, modeless)
- Style tests

### Risks
- QWidget event propagation (complex hierarchy)
- Layout algorithm edge cases
- Widget painting (complex state)
- Focus handling
- Drag and drop

### What Becomes Usable After Completion
- Traditional Qt desktop applications compile and run
- All basic widgets work
- Layout management works
- Dialog system works

## 8. Milestone 7: QML Engine

**Goal:** Implement QML engine with basic JavaScript support.

### Components to Implement

| Component | Status | Effort |
|-----------|--------|--------|
| QQmlEngine | Start | Very High |
| QQmlComponent | Start | Very High |
| QQmlContext | Start | High |
| QV4 JS engine | Start | Very High |
| QML parser | Start | Very High |
| QML compiler (bytecode) | Start | Very High |
| Property bindings | Start | Very High |
| QQmlProperty | Start | High |

### Dependencies
- Milestone 2 (QObject, meta-object)
- Milestone 6 (widgets for QQuickWidget)

### C++ Compatibility Work
- QQmlEngine FFI
- QQmlComponent FFI
- QML type registration FFI

### Testing Strategy
- QML parsing tests
- JavaScript execution tests
- Property binding tests
- Signal/slot bridge tests (C++ → QML)
- Component creation/incubation tests

### Risks
- Full ECMAScript support (Promise, async/await, generators)
- Garbage collection compatible with QObject lifetime
- QML property binding dependency tracking
- QML type system integration

### What Becomes Usable After Completion
- Basic QML applications run
- QML/JS interop works
- Property bindings update correctly

## 9. Milestone 8: Qt Quick (Rendering)

**Goal:** Implement Qt Quick with scene graph rendering.

### Components to Implement

| Component | Status | Effort |
|-----------|--------|--------|
| QQuickItem | Start | Very High |
| QQuickWindow | Start | Very High |
| QQuickView | Start | High |
| Scene graph (QSGNode, QSGGeometry) | Start | Very High |
| Scene graph render loop | Start | Very High |
| RHI (QRhi) integration | Start | Very High |
| Quick items (Rectangle, Item, Text, Image) | Start | High |
| Quick handlers (TapHandler, DragHandler) | Start | High |

### Dependencies
- Milestone 7 (QML engine)
- Milestone 5 (GUI, painting)
- Platform plugin with OpenGL/Vulkan support

### C++ Compatibility Work
- QQuickItem C++ wrapper
- QQuickWindow FFI
- Scene graph node FFI

### Testing Strategy
- QQuickItem property tests
- Scene graph batching tests
- RHI rendering tests (Vulkan, OpenGL)
- Touch/mouse input handler tests
- Animation tests

### Risks
- Scene graph batching correctness
- RHI backend compatibility (Vulkan + OpenGL + D3D12 + Metal)
- Texture management
- Shader compilation and management

### What Becomes Usable After Completion
- QML Quick applications run
- 2D rendering works
- Touch input handling
- Basic animations

## 10. Milestone 9: Additional Modules

**Goal:** Implement remaining modules as needed.

### Components to Implement

| Component | Priority | Effort |
|-----------|----------|--------|
| Qt SQL | High | Medium |
| Qt DBus | Medium | Medium |
| Qt Concurrent | Low | Low |
| Qt Test | Low | Low |
| Qt SVG | Medium | Medium |
| Qt SerialPort | Medium | Low |
| Qt MQTT | Medium | Low |

### Dependencies
- Prior milestones as needed

### Testing Strategy
- API compatibility tests
- Integration tests with sample applications

### What Becomes Usable After Completion
- Each module adds specific functionality
- Database access
- D-Bus communication
- Serial port access
- MQTT messaging

## 11. Milestone 10: Platform Plugins

**Goal:** Implement production-quality platform plugins.

### Platform Plugins to Implement

| Plugin | Priority | Effort |
|--------|----------|--------|
| Offscreen | Done in M5 | — |
| XCB (Linux/X11) | High | Very High |
| Wayland | High | Very High |
| Cocoa (macOS) | Medium | Very High |
| Windows | Medium | Very High |
| EGLFS (Embedded) | Low | High |

### Dependencies
- Milestone 5 (GUI foundation)
- Platform-specific native libraries

### C++ Compatibility Work
- Platform plugin interface FFI
- Plugin discovery and loading

### Testing Strategy
- Window creation and management
- Input event handling (mouse, keyboard, touch)
- Clipboard operations
- Cursor handling
- Screen discovery and geometry
- Multi-monitor support

### What Becomes Usable After Completion
- Full desktop applications work
- Production-quality rendering
- Proper platform integration (native menus, file dialogs, etc.)

## 12. Parallel Tracks

### Track A: C++ Compatibility Layer
Runs in parallel throughout all milestones:
- Public header maintenance
- C++ wrapper class development
- FFI function implementation
- CMake config file generation

### Track B: Code Generation Tools
Can be developed independently:
- `moc` — reimplemented in Rust (compatible output)
- `uic` — reimplemented in Rust (compatible output)
- `rcc` — reimplemented in Rust (compatible output)
- `syncqt` — reimplemented in Rust (header synchronization)
- `qmltyperegistrar` — reimplemented in Rust

### Track C: Testing Infrastructure
Runs in parallel throughout:
- API compatibility tests
- Differential tests (original Qt vs Rust Qt)
- ABI tests
- Runtime conformance tests
- Performance benchmarks

## 13. Risk Mitigation by Milestone

| Milestone | Major Risks | Mitigation |
|-----------|------------|------------|
| M1 (Core types) | QString UTF-16 complexity | Start with UTF-8 internal, convert at FFI |
| M2 (QObject) | vtable layout compatibility | Use C++ wrapper classes for QObject |
| M3 (Event system) | Event loop integration | Support both raw poll() and GLib integration |
| M4 (Network) | TLS complexity | Use rustls (pure Rust, no system deps) |
| M5 (GUI) | QPainter quality | Use skia-safe for high-quality rendering |
| M6 (Widgets) | QWidget complexity | Start with minimal widget set |
| M7 (QML) | JS engine complexity | Consider wrapping SpiderMonkey or V8 |
| M8 (Quick) | Scene graph complexity | Start with basic render loop |
| M9 (Extras) | Module complexity | Implement only as needed |
| M10 (Platform) | Platform-specific code | Start with offscreen, add platform plugins gradually |

## 14. Estimated Complexity per Milestone

| Milestone | Complexity | Rust Implementation Effort |
|-----------|-----------|--------------------------|
| M1: Foundation Types | Medium | ~3 months |
| M2: QObject | Very High | ~6 months |
| M3: Event + Threading | High | ~4 months |
| M4: Network | High | ~4 months |
| M5: GUI Foundation | Very High | ~6 months |
| M6: Widgets | Very High | ~8 months |
| M7: QML Engine | Very High | ~12 months |
| M8: Qt Quick | Very High | ~8 months |
| M9: Additional Modules | Variable | ~1-2 months each |
| M10: Platform Plugins | Very High | ~12 months each |

**Note:** These are rough estimates. Actual effort depends on team size, expertise, and specific compatibility requirements.

## 15. Recommended Agent Execution Order

1. **Agent 1: Foundation Types** — Implement qt-ffi, QString, QByteArray, QVariant
2. **Agent 2: QObject** — Implement QObject, meta-object, signals/slots
3. **Agent 3: Event System** — Implement event loop, timers, threading
4. **Agent 4: Network** — Implement TCP, UDP, HTTP client
5. **Agent 5: GUI** — Implement QPainter, QImage, offscreen platform
6. **Agent 6: C++ Headers** — Maintain compatibility headers throughout
7. **Agent 7: Tools** — Implement compatible moc, uic, rcc
