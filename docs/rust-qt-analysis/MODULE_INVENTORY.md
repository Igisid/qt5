# Module Inventory — Qt 6 Development Branch

## 1. Methodology

This inventory documents each Qt module based on actual source tree inspection.
For each module, the following is recorded:
- Module name and directory
- Main purpose and functionality
- Public API location
- Source implementation location
- Build configuration
- Direct dependencies
- Transitive dependencies
- Platform-specific components
- Generated code dependencies
- External library dependencies
- Approximate complexity
- Rust reimplementation difficulty

Complexity and difficulty are assessed on a scale: **Low**, **Medium**, **High**, **Very High**.

---

## 2. Qt Base Modules

### 2.1 Qt Core (`qtbase/src/corelib/`)

**Directory:** `qtbase/src/corelib/`
**CMake Module:** `src/corelib/CMakeLists.txt`
**Public Headers:** `qtbase/src/corelib/` (syncqt-generated)
**Implementation:** `qtbase/src/corelib/**/*.cpp`

**Main Purpose:**
- Foundational Qt functionality: object model, containers, strings, I/O, threading, events, meta-object system, JSON, XML
- The absolute base — every other Qt module depends on it

**Key Classes:**
- `QObject`, `QMetaObject`, `QMetaType`, `QMetaMethod`, `QMetaProperty`
- `QString`, `QByteArray`, `QStringView`, `QChar`
- `QList`, `QVector`, `QHash`, `QMap`, `QSet`
- `QVariant`, `QSharedPointer`, `QWeakPointer`, `QScopedPointer`
- `QThread`, `QMutex`, `QSemaphore`, `QWaitCondition`
- `QEvent`, `QCoreApplication`, `QEventLoop`
- `QTimer`, `QDateTime`, `QDate`, `QTime`
- `QIODevice`, `QFile`, `QDir`, `QFileInfo`, `QBuffer`
- `QJsonDocument`, `QJsonObject`, `QJsonArray`, `QJsonValue`
- `QRegularExpression`, `QUrl`, `QUuid`
- `QDebug`, `QLoggingCategory`

**Build Configuration:**
- No Qt dependencies
- Feature system: `qt_feature()` in `configure.cmake` (~300+ features)
- AUTOMOC required (Q_OBJECT in corelib)
- Platform-specific conditional compilation: `Q_OS_*` macros

**Dependencies:**
- Direct: None (pure foundation)
- External: freetype, harfbuzz, pixman, pcre2, double-conversion, zlib, libpng, libjpeg

**Platform-Specific:**
- `thread/qthread_unix.cpp` / `qthread_win.cpp`
- `event/qeventdispatcher_unix.cpp` / `qeventdispatcher_win.cpp` / `qeventdispatcher_glib.cpp`
- `plugin/qplugin.h` (cross-platform)
- JNI support on Android

**Generated Code Dependencies:**
- AUTOMOC (moc generates `moc_*.cpp` for every Q_OBJECT class)
- CBR/MOC JSON for metatype generation

**External Dependencies:**
- freetype (font rasterizer)
- harfbuzz (OpenType shaping)
- pixman (pixel operations)
- pcre2 (regex)
- double-conversion (number↔string)
- zlib (compression)
- libpng, libjpeg (image formats)

**Approximate Complexity:** **Very High**
- ~540 public headers
- ~1000+ implementation files
- Deep internal API (`*_p.h`)
- Meta-object system is central to everything

**Rust Reimplementation Difficulty:** **Very High**
- QObject and meta-object system are fundamental
- Containers need Qt-compatible memory layout and CoW semantics
- QString requires UTF-16 handling with surrogate pairs
- Threading primitives need exact Qt semantics
- Event system requires exact behavior matching

---

### 2.2 Qt Gui (`qtbase/src/gui/`)

**Directory:** `qtbase/src/gui/`
**Public Headers:** `qtbase/src/gui/` (syncqt-generated)
**Implementation:** `qtbase/src/gui/**/*.cpp`

**Main Purpose:**
- Window system integration (via QPA)
- Painting infrastructure (QPainter, QPixmap, QImage)
- Text and font handling
- OpenGL/Vulkan integration
- Drag & drop, clipboard
- Image format support

**Key Classes:**
- `QGuiApplication`, `QWindow`, `QScreen`
- `QPainter`, `QPaintEngine`, `QPixmap`, `QImage`, `QBitmap`
- `QFont`, `QFontDatabase`, `QTextDocument`, `QTextBlock`
- `QOpenGLContext`, `QOpenGLFunctions`, `QOpenGLShaderProgram`
- `QRhi` (Render Hardware Interface)
- `QPalette`, `QCursor`, `QClipboard`
- `QValidator`, `QInputMethod`

**Dependencies:**
- Direct: `Qt::Core`
- External: freetype, harfbuzz, pixman, pcre2, wayland, xcb

**Platform-Specific:**
- `gui/platform/` — platform-specific utilities (darwin, unix, windows, ios, android)
- `gui/platform/darwin/` — macOS/iOS
- `gui/platform/unix/` — Unix/Linux
- `gui/platform/windows/` — Windows

**Generated Code Dependencies:**
- AUTOMOC for QObject-based GUI classes

**External Dependencies:**
- freetype, harfbuzz (fonts)
- pixman (compositing)
- wayland, xcb (protocol headers)

**Approximate Complexity:** **Very High**
- ~433 public headers
- ~800+ implementation files
- Complex painting pipeline
- QPA interface requires deep platform integration

**Rust Reimplementation Difficulty:** **Very High**
- QPA requires native platform code
- QPainter rendering pipeline is complex
- Font handling with HarfBuzz/Freetype
- OpenGL/Vulkan integration via RHI

---

### 2.3 Qt Widgets (`qtbase/src/widgets/`)

**Directory:** `qtbase/src/widgets/`
**Public Headers:** `qtbase/src/widgets/` (syncqt-generated)
**Implementation:** `qtbase/src/widgets/**/*.cpp`

**Main Purpose:**
- Traditional widget-based UI framework
- Model/View architecture
- Graphics View framework
- Dialogs, styles, layouts

**Key Classes:**
- `QWidget`, `QApplication`, `QMainWindow`, `QDialog`
- `QPushButton`, `QLabel`, `QLineEdit`, `QTextEdit`
- `QLayout`, `QHBoxLayout`, `QVBoxLayout`, `QGridLayout`
- `QStyle`, `QCommonStyle`, `QFusionStyle`, `QWindowsStyle`
- `QAbstractItemView`, `QAbstractItemModel`, `QStandardItemModel`
- `QGraphicsView`, `QGraphicsScene`, `QGraphicsItem`
- `QMessageBox`, `QFileDialog`, `QInputDialog`, `QColorDialog`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`

**Platform-Specific:**
- Widget rendering depends on platform backends
- Styles: `widgets/styles/` (Fusion, Windows, macOS hints)

**Approximate Complexity:** **Very High**
- ~200 public headers
- ~600+ implementation files
- Complex event propagation through widget tree
- Layout algorithm is intricate

**Rust Reimplementation Difficulty:** **Very High**
- QWidget event lifecycle is deeply integrated with platform
- Layout engine is complex
- Styles and themes require platform knowledge
- ~144 widget types

---

### 2.4 Qt Network (`qtbase/src/network/`)

**Directory:** `qtbase/src/network/`
**Public Headers:** `qtbase/src/network/` (syncqt-generated)
**Implementation:** `qtbase/src/network/**/*.cpp`

**Main Purpose:**
- Low-level networking (TCP, UDP, UDP broadcast)
- HTTP/HTTPS client
- FTP support (legacy)
- SSL/TLS (integrated with OpenSSL)
- Local networking (interfaces, addresses)

**Key Classes:**
- `QTcpSocket`, `QUdpSocket`, `QLocalSocket`, `QLocalServer`
- `QNetworkAccessManager`, `QNetworkRequest`, `QNetworkReply`
- `QSslSocket`, `QSslConfiguration`, `QSslCertificate`
- `QNetworkInterface`, `QHostAddress`, `QHostInfo`
- `QTcpServer`, `QUdpSocket`
- `QHttpMultiPart`, `QHttpPart`

**Dependencies:**
- Direct: `Qt::Core`
- External: OpenSSL (optional)

**Platform-Specific:**
- DNS resolution (platform-specific)
- Proxy configuration (platform-specific)
- Network information (D-Bus on Linux, WinNSD on Windows)

**Generated Code Dependencies:**
- AUTOMOC for signal/slot networking callbacks

**External Dependencies:**
- OpenSSL (TLS/SSL)

**Approximate Complexity:** **Medium**
- ~80 public headers
- ~200 implementation files
- Well-structured, well-tested

**Rust Reimplementation Difficulty:** **Medium**
- TCP/UDP sockets can use `mio` or `tokio`
- HTTP client requires careful state machine implementation
- TLS needs OpenSSL integration
- Event-driven model maps well to async Rust

---

### 2.5 Qt SQL (`qtbase/src/sql/`)

**Directory:** `qtbase/src/sql/`
**Public Headers:** `qtbase/src/sql/` (syncqt-generated)
**Implementation:** `qtbase/src/sql/**/*.cpp`

**Main Purpose:**
- Database abstraction layer
- SQL driver plugin system

**Key Classes:**
- `QSqlDatabase`, `QSqlQuery`, `QSqlRecord`, `QSqlField`
- `QSqlError`, `QSqlDriver`, `QSqlDriverCreator`
- `QSqlTableModel`, `QSqlRelationalTableModel`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Network`

**Platform-Specific:** None directly (drivers are plugins)

**External Dependencies:**
- SQLite (bundled)
- ODBC (platform)
- PostgreSQL, MySQL (system libraries)

**Approximate Complexity:** **Medium**
- ~30 public headers
- ~80 implementation files

**Rust Reimplementation Difficulty:** **Medium**
- Driver plugin system is straightforward to replicate
- SQLite integration with rusqlite or sqlx
- Driver abstraction layer is clean C++ API

---

### 2.6 Qt DBus (`qtbase/src/dbus/`)

**Directory:** `qtbase/src/dbus/`
**Public Headers:** `qtbase/src/dbus/` (syncqt-generated)
**Implementation:** `qtbase/src/dbus/**/*.cpp`

**Main Purpose:**
- D-Bus message bus integration
- XML-to-C++ code generation for D-Bus interfaces

**Key Classes:**
- `QDBusConnection`, `QDBusMessage`, `QDBusReply`
- `QDBusAbstractAdaptor`, `QDBusAbstractInterface`
- `QDBusServiceWatcher`, `QDBusConnectionInterface`

**Dependencies:**
- Direct: `Qt::Core`

**External Dependencies:**
- libdbus (system)

**Generated Code Dependencies:**
- `qdbuscpp2xml` — C++ to D-Bus XML
- `qdbusxml2cpp` — D-Bus XML to C++ proxy/adaptor code

**Approximate Complexity:** **Medium**
- ~20 public headers
- ~40 implementation files

**Rust Reimplementation Difficulty:** **Medium**
- D-Bus protocol is well-defined
- `zbus` crate can handle most D-Bus functionality
- Code generation tools need reimplementing

---

### 2.7 Qt Concurrent (`qtbase/src/concurrent/`)

**Directory:** `qtbase/src/concurrent/`
**Public Headers:** `qtbase/src/concurrent/`
**Implementation:** `qtbase/src/concurrent/**/*.cpp`

**Main Purpose:**
- High-level API for parallel computation
- Task-based parallelism

**Key Classes:**
- `QConcurrent`, `QFuture`, `QFutureWatcher`
- `QRunnable`, `QThreadPool`, `QThreadPool`
- `QtConcurrent::map`, `QtConcurrent::filter`, `QtConcurrent::mapped`

**Dependencies:**
- Direct: `Qt::Core`

**Approximate Complexity:** **Low**
- ~10 public headers
- ~20 implementation files

**Rust Reimplementation Difficulty:** **Low**
- `rayon` crate handles most of this
- `QFuture` maps to `futures::Future`

---

### 2.8 Qt Test (`qtbase/src/testlib/`)

**Directory:** `qtbase/src/testlib/`
**Public Headers:** `qtbase/src/testlib/`
**Implementation:** `qtbase/src/testlib/**/*.cpp`

**Main Purpose:**
- Unit testing framework
- Benchmarking
- Signal/slot testing utilities

**Key Classes:**
- `QTest`, `QTEST_APPLESS_MAIN`, `QTEST_MAIN`
- `QCOMPARE`, `QVERIFY`, `QSKIP`, `QBENCHMARK`
- `QSignalSpy`, `QSignalMapper`

**Dependencies:**
- Direct: `Qt::Core`

**Approximate Complexity:** **Low**
- ~10 public headers
- ~30 implementation files

**Rust Reimplementation Difficulty:** **Low**
- Can use `rstest` or build custom test framework
- Signal spy pattern is straightforward

---

### 2.9 Qt XML (`qtbase/src/xml/`)

**Directory:** `qtbase/src/xml/`
**Public Headers:** `qtbase/src/xml/`
**Implementation:** `qtbase/src/xml/**/*.cpp`

**Main Purpose:**
- SAX-based XML parsing
- DOM-based XML parsing

**Key Classes:**
- `QXmlStreamReader`, `QXmlStreamWriter`
- `QDomDocument`, `QDomElement`, `QDomNode`

**Dependencies:**
- Direct: `Qt::Core`

**Approximate Complexity:** **Low**
- ~15 public headers
- ~30 implementation files

**Rust Reimplementation Difficulty:** **Low**
- `quick-xml` crate covers SAX-style
- DOM can be built on top

---

### 2.10 Qt PrintSupport (`qtbase/src/printsupport/`)

**Directory:** `qtbase/src/printsupport/`
**Public Headers:** `qtbase/src/printsupport/`
**Implementation:** `qtbase/src/printsupport/**/*.cpp`

**Main Purpose:**
- Printing support across platforms

**Key Classes:**
- `QPrinter`, `QPrintDialog`, `QPrintPreviewDialog`
- `QPrintPreviewWidget`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`, `Qt::Widgets`

**External Dependencies:**
- CUPS (Linux), Windows Print Spooler, macOS Printing

**Approximate Complexity:** **Medium**
- ~10 public headers
- ~40 implementation files

**Rust Reimplementation Difficulty:** **High**
- Platform-specific printing APIs are complex
- CUPS integration on Linux
- Windows GDI printing

---

## 3. Declarative and UI Modules

### 3.1 Qt QML (`qtdeclarative/src/qml/`)

**Directory:** `qtdeclarative/src/qml/`
**Public Headers:** `qtdeclarative/src/qml/`
**Implementation:** `qtdeclarative/src/qml/**/*.cpp`

**Main Purpose:**
- QML engine (JavaScript runtime, object creation)
- QML/JS interpreter (QV4 engine)
- QML type system and property binding
- QML compiler (bytecode generation)

**Key Classes:**
- `QQmlEngine`, `QQmlComponent`, `QQmlContext`
- `QQmlIncubator`, `QQmlProperty`, `QQmlError`
- `QJSEngine`, `QJSValue`, `QJSEngine`
- `QQmlBinding`, `QQmlNotifier`, `QQmlPropertyCache`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Network`
- External: sqlite (LocalStorage)

**Generated Code Dependencies:**
- `qmltyperegistrar` — generates type registration code
- QML compiler (`qmltc`) — ahead-of-time compilation
- `qmll` — QML language server and tooling
- Parser generator from `qqmljs.g`

**External Dependencies:**
- sqlite (QML LocalStorage)

**Approximate Complexity:** **Very High**
- ~100 public headers
- ~500+ implementation files
- Complete JS engine with GC
- Custom bytecode VM (MoTH)
- JIT compiler

**Rust Reimplementation Difficulty:** **Very High**
- Full ECMAScript engine is a massive undertaking
- QML bytecode format needs preservation
- Property binding system is deeply integrated
- GC needs to be compatible with QObject lifetime

---

### 3.2 Qt Quick (`qtdeclarative/src/quick/`)

**Directory:** `qtdeclarative/src/quick/`
**Public Headers:** `qtdeclarative/src/quick/`
**Implementation:** `qtdeclarative/src/quick/**/*.cpp`

**Main Purpose:**
- Declarative UI framework
- Scene graph rendering pipeline
- Touch and gesture handling

**Key Classes:**
- `QQuickItem` (fundamental element)
- `QQuickWindow` (rendering window)
- `QQuickView` (embeds engine + window)
- `QSGNode`, `QSGGeometry`, `QSGMaterial` (scene graph)
- `QQuickRenderLoop`, `QSGRenderLoop`
- `QQuickTapHandler`, `QQuickDragHandler` (modern input)

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`
- Optional: `Qt::ShaderTools` (QSB)

**Platform-Specific:**
- Scene graph backend: RHI-based or direct OpenGL/Vulkan/D3D
- Render loop threading (basic vs threaded)

**Generated Code Dependencies:**
- QML type registration for QQuick types
- QSB (Qt Shader Bytecode) compilation

**Approximate Complexity:** **Very High**
- ~80 public headers
- ~400+ implementation files
- Scene graph batching and rendering is complex
- ~476 QML_NAMED_ELEMENT declarations

**Rust Reimplementation Difficulty:** **Very High**
- Scene graph pipeline requires GPU knowledge
- QQuickItem property binding is integral to QML
- Modern input handlers need platform knowledge
- Integration with RHI for cross-platform rendering

---

### 3.3 Qt Quick Controls (`qtdeclarative/src/quickcontrols/` and `quicktemplates/`)

**Directory:** `qtdeclarative/src/quicktemplates/`
**Public Headers:** `qtdeclarative/src/quicktemplates/`
**Implementation:** `qtdeclarative/src/quicktemplates/**/*.cpp`

**Main Purpose:**
- Standard UI controls for QML/Quick
- Pluggable style system

**Key Classes:**
- `QQuickControl` (base for all controls)
- `QQuickButton`, `QQuickTextField`, `QQuickSlider`
- `QQuickProgressBar`, `QQuickComboBox`
- `QQuickMenu`, `QQuickMenuItem`, `QQuickMenuBar`
- `QQuickTableView`, `QQuickListView`, `QQuickGridView`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`, `Qt::Quick`

**Approximate Complexity:** **Medium**
- ~50 public headers
- ~227 implementation files

**Rust Reimplementation Difficulty:** **Medium**
- Controls are QML-based, less C++ heavy
- Style system is plugin-based
- Can be ported incrementally

---

### 3.4 Qt Quick Layouts (`qtdeclarative/src/quicklayouts/`)

**Directory:** `qtdeclarative/src/quicklayouts/`

**Main Purpose:**
- Declarative layout system for QML (flex, grid, box)

**Key Classes:**
- `QQuickLinearLayout`, `QQuickGridLayout`
- `QQuickFlexBoxLayout`, `QQuickStackLayout`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`, `Qt::Quick`

**Approximate Complexity:** **Medium**
- ~5 public headers
- ~30 implementation files

**Rust Reimplementation Difficulty:** **Medium**
- Layout algorithms are pure computation
- Can be implemented in Rust

---

### 3.5 Qt Shader Tools (`qtshadertools/src/shadertools/`)

**Directory:** `qtshadertools/`
**Public Headers:** `qtshadertools/src/shadertools/`
**Implementation:** `qtshadertools/src/shadertools/**/*.cpp`

**Main Purpose:**
- Shader compilation and optimization
- GLSL to SPIRV conversion
- SPIRV cross-compilation

**Key Classes:**
- `QShader`, `QShaderStage`, `QShaderInstruction`
- `QSPIRVCompiler`, `QSPIRVShader`
- `QShaderBaker`, `QShaderRewriter`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`

**External Dependencies:**
- glslang (GLSL parser/validator/compiler)
- SPIRV-Cross (SPIRV to GLSL/HLSL)

**Approximate Complexity:** **High**
- ~15 public headers
- ~80 implementation files
- Deep shader infrastructure

**Rust Reimplementation Difficulty:** **High**
- glslang integration needed
- SPIRV handling is binary protocol
- Could use `naga` crate as alternative

---

## 4. Additional Modules

### 4.1 Qt 3D (`qt3d/`)

**Directory:** `qt3d/`
**Public Headers:** `qt3d/src/{core,render,animation,input,logic,extras}/`
**QML Imports:** Quick3D module

**Main Purpose:**
- Component-based 3D graphics engine
- Frontend/backend architecture

**Key Classes:**
- `QNode` (base for all 3D entities)
- `QGeometry`, `QMesh`, `QMaterial`
- `QRenderPass`, `QShaderProgram`, `QShaderData`
- `QForwardRenderer`, `QSceneLoader`
- `QPhongMaterial`, `QMetalRoughMaterial`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`, `Qt::Quick` (QML), `Qt::ShaderTools`
- Optional: `Qt::Multimedia`

**Approximate Complexity:** **Very High**
- ~100 public headers across submodules
- ~300+ implementation files
- Frontend/backend architecture
- ~211 QML_NAMED_ELEMENT declarations
- Multiple renderer backends (RHI, OpenGL)

**Rust Reimplementation Difficulty:** **Very High**
- Rendering pipeline is complex
- Shader management requires GPU knowledge
- Frontend/backend communication is intricate

---

### 4.2 Qt Multimedia (`qtmultimedia/`)

**Directory:** `qtmultimedia/`
**Public Headers:** `qtmultimedia/src/multimedia/`
**QML Imports:** QtMultimedia module

**Main Purpose:**
- Audio/video playback and recording
- Camera access
- Media processing pipeline

**Key Classes:**
- `QMediaPlayer`, `QMediaDevices`, `QMediaFormat`
- `QCamera`, `QVideoSink`, `QVideoFrame`
- `QMediaRecorder`, `QAudioOutput`, `QAudioInput`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`, `Qt::Quick`
- Backend plugins: GStreamer, DirectShow, AVFoundation

**Approximate Complexity:** **Very High**
- ~30 public headers
- ~150+ implementation files
- Heavy backend plugin dependency
- 24 QML_NAMED_ELEMENT declarations

**Rust Reimplementation Difficulty:** **Very High**
- Media pipelines are platform-specific
- Backend abstraction is complex
- Requires FFMPEG/GStreamer integration

---

### 4.3 Qt Location (`qtlocation/`)

**Directory:** `qtlocation/`
**Public Headers:** `qtlocation/src/location/`
**QML Imports:** QtLocation module

**Main Purpose:**
- Mapping and geolocation
- Route planning and POI data

**Key Classes:**
- `QGeoServiceProvider`, `QGeoCoordinate`
- `QGeoMap`, `QGeoMapItem`
- `QGeoPositionInfoSource`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`, `Qt::Quick`, `Qt::Positioning`
- Backend plugins: OSM, MapBox, Here, Esri

**Approximate Complexity:** **High**
- ~20 public headers
- ~100+ implementation files
- Plugin-based backends

**Rust Reimplementation Difficulty:** **High**
- Map rendering is complex
- Multiple backend plugins needed

---

### 4.4 Qt Tools (`qttools/`)

**Directory:** `qttools/`
**Public Headers:** `qttools/src/{assistant,designer,linguist,qdoc,...}/`

**Main Purpose:**
- Developer tools: Designer, Assistant, Linguist, QDoc

**Key Submodules:**
- **Designer:** Visual UI editor (~248 headers)
- **Assistant:** Help documentation browser
- **Linguist:** Translation management
- **QDoc:** Documentation generator

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`, `Qt::Widgets`, `Qt::Quick` (designer)

**Approximate Complexity:** **Very High** (Designer alone)
- Designer: ~248 headers, full IDE-like application
- Assistant: ~50 headers
- Linguist: ~30 headers

**Rust Reimplementation Difficulty:** **High**
- Designer is a massive GUI application
- Could be reimplemented in Rust + QML eventually
- Not critical for framework compatibility

---

### 4.5 Qt Serial Port (`qtserialport/`)

**Directory:** `qtserialport/`
**Main Purpose:** Serial port access

**Key Classes:** `QSerialPort`, `QSerialPortInfo`

**Dependencies:**
- Direct: `Qt::Core`

**Approximate Complexity:** **Low**
- ~5 public headers
- ~15 implementation files

**Rust Reimplementation Difficulty:** **Low**
- `serialport` crate available
- Simple API surface

---

### 4.6 Qt MQTT (`qtmqtt/`)

**Directory:** `qtmqtt/`
**Main Purpose:** MQTT protocol implementation

**Key Classes:** `QMqttClient`, `QMqttMessage`, `QMqttTopicFilter`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Network`

**Approximate Complexity:** **Low**
- ~10 public headers
- ~30 implementation files

**Rust Reimplementation Difficulty:** **Low**
- `rumqtt` crate available
- Protocol implementation is standard

---

### 4.7 Qt Connectivity (`qtconnectivity/`)

**Directory:** `qtconnectivity/`
**Main Purpose:** Bluetooth and NFC

**Key Classes:** `QBluetoothDeviceDiscoveryControl`, `QNfcManager`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Network`, `Qt::Quick`

**Platform-Specific:**
- BlueZ on Linux
- CoreBluetooth on iOS/macOS
- Android Bluetooth API

**Approximate Complexity:** **Medium**
- ~15 public headers
- ~50 implementation files

**Rust Reimplementation Difficulty:** **Medium**
- Platform-specific Bluetooth APIs
- No mature Rust Bluetooth library yet

---

### 4.8 Qt Positioning (`qtpositioning/`)

**Directory:** `qtpositioning/`
**Main Purpose:** GPS, satellite, and IP-based positioning

**Key Classes:** `QGeoPositionInfoSource`, `QGeoCoordinate`, `QGeoSatelliteInfoSource`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Positioning`, `Qt::Quick`
- Backend plugins: GPS, IP, Mock

**Approximate Complexity:** **Medium**

**Rust Reimplementation Difficulty:** **Medium**
- Platform-specific positioning APIs

---

### 4.9 Qt SVG (`qtsvg/`)

**Directory:** `qtsvg/`
**Main Purpose:** SVG rendering and generation

**Key Classes:** `QSvgRenderer`, `QSvgGenerator`, `QSvgHandler`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`

**Approximate Complexity:** **Medium**
- SVG parsing and rendering
- ~10 public headers
- ~40 implementation files

**Rust Reimplementation Difficulty:** **Medium**
- `resvg` crate available
- Generator needs custom work

---

### 4.10 Qt Sensors (`qtsensors/`)

**Directory:** `qtsensors/`
**Main Purpose:** Device sensor access

**Key Classes:** `QSensor`, `QAccelerometer`, `QGyroscope`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Quick`

**Platform-Specific:**
- Linux evdev
- iOS CoreMotion
- Android SensorManager

**Approximate Complexity:** **Medium**

**Rust Reimplementation Difficulty:** **High**
- Platform-specific sensor APIs

---

### 4.11 Qt WebSockets (`qtwebsockets/`)

**Directory:** `qtwebsockets/`
**Main Purpose:** WebSocket client/server

**Key Classes:** `QWebSocket`, `QWebSocketServer`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Network`

**Approximate Complexity:** **Low**

**Rust Reimplementation Difficulty:** **Low**
- `tokio-tungstenite` or `websockets` crates

---

### 4.12 Qt WebChannel (`qtwebchannel/`)

**Directory:** `qtwebchannel/`
**Main Purpose:** IPC between C++ and JavaScript (Qt Quick/HTML)

**Key Classes:** `QWebChannel`, `QAbstractWebChannel`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Qml`

**Approximate Complexity:** **Low**

**Rust Reimplementation Difficulty:** **Low**
- JSON-RPC based, straightforward to implement

---

### 4.13 Qt Wayland (`qtwayland/`)

**Directory:** `qtwayland/`
**Main Purpose:** Wayland client and compositor support

**Key Classes:** `QWaylandWindow`, `QWaylandIntegration`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`

**Approximate Complexity:** **High**
- Wayland protocol is complex
- Client + compositor + extensions

**Rust Reimplementation Difficulty:** **High**
- `smithay-client-toolkit` or `wayland-rs` available
- Protocol handling is intricate

---

### 4.14 Qt ActiveQt (`qtactiveqt/`)

**Directory:** `qtactiveqt/`
**Main Purpose:** Windows COM/ActiveQt integration (Windows only)

**Key Classes:** `QAxObject`, `QAxWidget`

**Dependencies:**
- Direct: `Qt::Core`, `Qt::Gui`, `Qt::Widgets`

**Platform:** Windows only

**Approximate Complexity:** **Medium**

**Rust Reimplementation Difficulty:** **Medium**
- `winapi`/`windows-rs` crates
- Platform-specific, not cross-platform

---

## 5. Module Summary Table

| Module | Headers | Impl Files | Complexity | Rust Difficulty | QML |
|--------|---------|-----------|------------|----------------|-----|
| Qt Core | ~540 | ~1000+ | Very High | Very High | No |
| Qt Gui | ~433 | ~800+ | Very High | Very High | No |
| Qt Widgets | ~200 | ~600+ | Very High | Very High | No |
| Qt Network | ~80 | ~200 | Medium | Medium | No |
| Qt SQL | ~30 | ~80 | Low | Low | No |
| Qt DBus | ~20 | ~40 | Medium | Medium | No |
| Qt Concurrent | ~10 | ~20 | Low | Low | No |
| Qt Test | ~10 | ~30 | Low | Low | No |
| Qt XML | ~15 | ~30 | Low | Low | No |
| Qt PrintSupport | ~10 | ~40 | Medium | High | No |
| Qt QML | ~100 | ~500+ | Very High | Very High | Yes |
| Qt Quick | ~80 | ~400+ | Very High | Very High | Yes |
| Qt Quick Controls | ~50 | ~227 | Medium | Medium | Yes |
| Qt Quick Layouts | ~5 | ~30 | Medium | Medium | Yes |
| Qt ShaderTools | ~15 | ~80 | High | High | No |
| Qt 3D | ~100 | ~300+ | Very High | Very High | Yes |
| Qt Multimedia | ~30 | ~150+ | Very High | Very High | Yes |
| Qt Location | ~20 | ~100+ | High | High | Yes |
| Qt Tools | ~350 | ~800+ | Very High | High | No |
| Qt SerialPort | ~5 | ~15 | Low | Low | No |
| Qt MQTT | ~10 | ~30 | Low | Low | No |
| Qt Connectivity | ~15 | ~50 | Medium | Medium | Yes |
| Qt Positioning | ~10 | ~40 | Medium | Medium | Yes |
| Qt SVG | ~10 | ~40 | Medium | Medium | No |
| Qt Sensors | ~15 | ~60 | Medium | High | Yes |
| Qt WebSockets | ~10 | ~30 | Low | Low | Yes |
| Qt WebChannel | ~5 | ~20 | Low | Low | Yes |
| Qt Wayland | ~15 | ~80 | High | High | Yes |
| Qt ActiveQt | ~10 | ~40 | Medium | Medium | No |

**Total Modules:** 45+ (including tools, compatibility, experimental)
**Modules with QML:** ~32
**Critical modules (must reimplement first):** Core, Gui, Network, QML, Quick
