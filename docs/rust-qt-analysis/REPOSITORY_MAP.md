# Repository Map — Qt 6 Development Branch Structure

## 1. Top-Level Directory Structure

```
/home/igor/Dev/Qt/qt5/                          # Monorepo root
├── CMakeLists.txt                               # Top-level CMake entry point
├── configure / configure.bat / configure.json   # Configuration system
├── init-repository / init-repository.pl         # Repository initialization scripts
├── cmake/                                       # Shared CMake modules
├── gradle/                                      # Gradle configuration (likely for CI)
├── coin/                                        # CI/coin system configuration
├── tests/                                       # Top-level test infrastructure
├── LICENSES/                                    # License texts
├── CHANGELOG.md                                 # Changelog
├── CONTRIBUTING.md                              # Contribution guidelines
├── GOVERNANCE.md                                # Project governance
├── SECURITY.md                                  # Security policy
├── REUSE.toml                                   # REUSE license metadata
├── _clang-format                                # Clang-format configuration
├── .gitattributes / .gitignore / .gitmodules    # Git configuration
├── .gigacode/                                   # GigaCode tooling config
├── .github/                                     # GitHub workflows
│
│  Qt Module Repositories (git submodules):
├── qtbase/          # Core Qt framework
├── qtdeclarative/   # QML/Qt Quick
├── qt3d/            # 3D graphics
├── qtmultimedia/    # Multimedia
├── qtlocation/      # Positioning and maps
├── qttools/         # Developer tools
├── qt5compat/       # Qt 5 compatibility
├── qtshadertools/   # Shader tools
├── qtquick3d/       # Simplified 3D for Quick
├── qtserialport/    # Serial ports
├── qtmqtt/          # MQTT
├── qtconnectivity/  # Bluetooth/NFC
├── qtcharts/        # Charts
├── qtsvg/           # SVG
├── qtsensors/       # Sensors
├── qtwebsockets/    # WebSocket
├── qtwebchannel/    # WebChannel
├── qtwayland/       # Wayland integration
├── qtactiveqt/      # ActiveQt (Windows COM)
├── qthttpserver/    # HTTP server
├── qtopcua/         # OPC UA
├── qtgrpc/          # gRPC
├── qtopenapi/       # OpenAPI
├── qtlottie/        # Lottie animations
├── qtlanguageserver/# Language Server Protocol
├── qtremoteobjects/ # Remote objects
├── qtscxml/         # SCXML state machines
├── qtspeech/        # Text-to-speech
├── qtimageformats/  # Image format plugins
├── qttranslations/  # Translation files
├── qtvirtualkeyboard/ # Virtual keyboard
├── qtwebview/       # WebView
├── qtdoc/           # Documentation
├── qtqa/            # QA tools
├── qtrepotools/     # Repo maintenance tools
├── qttasktree/      # Task tree
├── qtcanvaspainter/ # Canvas painter
├── qtgraphs/        # 2D/3D graphs
├── qtdatavis3d/     # 3D data visualization
├── qtcoap/          # CoAP protocol
├── qtconnectivity/  # Bluetooth/NFC
├── qtnetworkauth/   # OAuth
├── qtpositioning/   # Positioning
├── qtquick3dphysics/# 3D physics
├── qtquickeffectmaker/ # QML effect maker
├── qtquicktimeline/ # QML timeline
├── qtsensors/       # Sensors
├── qtserialbus/     # CAN/Modbus
└── qtdatavis3d/     # 3D data viz
```

## 2. qtbase — Core Framework

The most critical repository. Contains all fundamental Qt functionality.

```
qtbase/
├── CMakeLists.txt                     # Top-level CMake
├── configure / configure.cmake        # Configuration
├── cmake/                             # ~231 CMake helper modules
│   ├── QtSetup.cmake                  # Qt build setup
│   ├── QtBuild.cmake                  # Build configuration
│   ├── QtModuleHelpers.cmake          # qt_internal_add_module()
│   ├── QtPluginHelpers.cmake          # qt_internal_add_plugin()
│   ├── QtAutogenHelpers.cmake         # AUTOMOC integration
│   ├── QtFeature.cmake                # Feature configuration system
│   ├── QtToolHelpers.cmake            # qt_internal_add_tool()
│   ├── QtSyncQtHelpers.cmake          # syncqt header sync
│   ├── QtPublicDependencyHelpers.cmake# find_dependency()
│   ├── QtProcessConfigureArgs.cmake   # configure args processing
│   ├── Find*.cmake                    # ~50+ external lib finders
│   └── QtPostProcess.cmake            # Post-build processing
├── src/
│   ├── 3rdparty/                      # Vendored third-party libs (35+)
│   │   ├── freetype/                  # Font rasterizer
│   │   ├── harfbuzz-ng/               # OpenType shaping
│   │   ├── libpng/                    # PNG format
│   │   ├── libjpeg/                   # JPEG format
│   │   ├── zlib/                      # Compression
│   │   ├── pixman/                    # Pixel manipulation
│   │   ├── pcre2/                     # Regular expressions
│   │   ├── double-conversion/         # IEEE 754 string conversion
│   │   ├── sqlite/                    # SQLite
│   │   ├── tinycbor/                  # CBOR serialization
│   │   ├── dbus-ifaces/               # D-Bus interfaces
│   │   ├── wayland/                   # Wayland headers
│   │   ├── xcb/                       # XCB headers
│   │   └── ...
│   ├── corelib/                       # Qt Core
│   │   ├── global/                    # qglobal.h, qlogging.h, qcompilerdetection.h
│   │   ├── containers/                # QList, QVector, QHash, QMap
│   │   ├── text/                      # QString, QByteArray, QStringView
│   │   ├── kernel/                    # QObject, QMetaObject, QMetaType
│   │   ├── event/                     # QEvent, QEventLoop, QTimer
│   │   ├── thread/                    # QThread, QMutex, QAtomic
│   │   ├── io/                        # QFile, QDir, QIODevice
│   │   ├── time/                      # QDate, QTime, QDateTime
│   │   ├── serialization/             # QJsonDocument, QJsonValue
│   │   ├── plugin/                    # QPluginLoader, QFactoryLoader
│   │   ├── tools/                     # QBuffer, QSettings, QDebug
│   │   ├── xml/                       # QXmlStreamReader/Writer
│   │   └── jni/                       # JNI integration
│   ├── gui/                           # Qt Gui
│   │   ├── kernel/                    # QGuiApplication, QWindow, QScreen
│   │   ├── painting/                  # QPainter, QPixmap, QImage
│   │   ├── text/                      # QFont, QTextDocument
│   │   ├── image/                     # QImage, QPixmap, image formats
│   │   ├── platform/                  # QPA platform abstraction base
│   │   ├── rhi/                       # Rendering Hardware Interface
│   │   ├── opengl/                    # QOpenGLContext, QOpenGLShader
│   │   ├── animation/                 # QAbstractAnimation
│   │   ├── itemmodels/                # QStandardItemModel
│   │   └── math3d/                    # 3D math utilities
│   ├── widgets/                       # Qt Widgets
│   │   ├── kernel/                    # QWidget, QApplication, QLayout
│   │   ├── widgets/                   # QPushButton, QLabel, QLineEdit...
│   │   ├── dialogs/                   # QMessageBox, QFileDialog...
│   │   ├── styles/                    # QStyle, QCommonStyle, Fusion
│   │   ├── itemviews/                 # Model/View framework
│   │   ├── graphicsview/              # QGraphicsView, QGraphicsScene
│   │   └── effects/                   # QGraphicsEffect
│   ├── network/                       # Qt Network
│   │   └── (QTcpSocket, QNetworkAccessManager, QSslSocket...)
│   ├── concurrent/                    # Qt Concurrent
│   ├── dbus/                          # Qt D-Bus
│   ├── sql/                           # Qt SQL
│   ├── printsupport/                  # Printing
│   ├── testlib/                       # QTest
│   ├── tools/                         # moc, uic, rcc, syncqt, qdbus...
│   ├── platformsupport/               # Platform support code
│   │   ├── fbconvenience/             # Framebuffer support
│   │   ├── input/                     # evdev, libinput, tslib
│   │   ├── kmsconvenience/            # KMS/DRM support
│   │   ├── devicediscovery/           # Device discovery
│   │   └── fontdatabases/             # Font database backends
│   ├── plugins/                       # Plugin system
│   │   ├── platforms/                 # 21 platform plugins (xcb, wayland, cocoa...)
│   │   ├── styles/                    # Style plugins
│   │   ├── imageformats/              # Image format plugins
│   │   ├── sqldrivers/                # SQL driver plugins
│   │   ├── generic/                   # Generic plugins
│   │   ├── platforminputcontexts/     # IME plugins
│   │   ├── platformthemes/            # Theme plugins
│   │   ├── tls/                       # TLS backend plugins
│   │   └── networkinformation/        # Network info plugins
│   └── entrypoint/                    # Qt application entry point
├── mkspecs/                           # qmake mkspecs (legacy)
├── qmake/                             # qmake build tool (legacy)
├── lib/                               # Built libraries output
├── bin/                               # Built tools output
├── libexec/                           # Helper executables
├── dist/                              # Distribution configuration
├── examples/                          # Example applications
├── tests/                             # Test suite
└── util/                              # Build utilities
```

## 3. qtdeclarative — QML and Qt Quick

```
qtdeclarative/
├── CMakeLists.txt
├── configure.cmake
├── src/
│   ├── qml/                           # QML Engine
│   │   ├── qml/                       # QQmlEngine, QQmlComponent, QQmlContext
│   │   ├── jsruntime/                 # QV4 JS engine (qv4engine, qv4global)
│   │   ├── parser/                    # QML parser (lexer, AST, grammar)
│   │   ├── compiler/                  # QML → bytecode compiler
│   │   ├── jit/                       # JIT compiler for QML/JS
│   │   ├── metaobject/                # QQmlMetaObject, QQmlPropertyCache
│   │   ├── models/                    # QML models
│   │   ├── network/                   # QML network types
│   │   ├── common/                    # Shared QML components
│   │   └── util/                      # QML utilities
│   ├── quick/                         # Qt Quick
│   │   ├── coreapi/                   # QSGNode, QSGGeometry, QSGMaterial
│   │   ├── items/                     # QQuickItem, QQuickPaintedItem
│   │   ├── window/                    # QQuickWindow
│   │   ├── scenegraph/               # Scene Graph rendering pipeline
│   │   ├── handlers/                  # Modern input handlers (Tap, Drag, Hover)
│   │   └── graphicspainter/          # Graphics painter
│   ├── quickcontrols/                 # Quick Controls 1 (legacy)
│   ├── quickcontrolsimpl/             # Quick Controls implementation
│   ├── quicktemplates/                # Quick Templates (Button, TextField...)
│   ├── quicklayouts/                  # Quick Layouts (flex, grid, box)
│   ├── quickdialogs/                  # QML dialogs
│   ├── quickwidgets/                  # QQuickWidget (QML in QWidget)
│   ├── quickvectorimage/              # SVG in Quick
│   ├── qmltyperegistrar/              # QML type registration codegen
│   ├── qmltc/                         # QML-to-C++ ahead-of-time compilation
│   ├── qmldebug/                      # QML debugging
│   ├── qmldesignsupport/              # Design support
│   ├── qmldom/                        # QML DOM manipulation
│   ├── qmlformat/                     # QML code formatter
│   ├── qmllint/                       # QML linter
│   ├── qmllocalstorage/               # QML LocalStorage
│   ├── qmlls/                         # QML Language Server
│   ├── qmlworkerscript/               # WorkerScript support
│   ├── qmlxmllistmodel/               # XMLListModel
│   ├── qmltest/                       # QML testing framework
│   ├── imports/                       # QML import plugins
│   │   ├── Qt/                        # Core Qt QML types
│   │   ├── QtQuick/                   # Qt Quick types
│   │   ├── QtQml/                     # QML engine types
│   │   └── QtQml.Workerscript/        # WorkerScript
│   ├── labs/                          # Experimental QML types
│   ├── particles/                     # Particle system
│   ├── effects/                       # Visual effects
│   ├── plugins/                       # QML plugin infrastructure
│   └── tools/                         # QML-specific tools
├── examples/
├── tests/
└── util/
```

## 4. qt3d — 3D Graphics

```
qt3d/
├── src/
│   ├── core/                          # qt3dcore: QNode, QGeometry, QMesh
│   ├── render/                        # qt3drender: QRenderAspect, QShader
│   ├── animation/                     # QAnimation, clip blending
│   ├── input/                         # QInputAspect, device backends
│   ├── logic/                         # QLogicAspect, scene scripting
│   ├── extras/                        # QForwardRenderer, materials, geometries
│   ├── quick3d/                       # QML 3D types (211 QML_NAMED_ELEMENT)
│   └── plugins/                       # 3D plugin infrastructure
```

## 5. qttools — Developer Tools

```
qttools/
├── src/
│   ├── assistant/                     # QHelpEngine, HelpViewer
│   ├── designer/                      # Qt Designer (248+ headers)
│   │   ├── lib/                       # Designer library
│   │   └── src/                       # Designer application
│   ├── linguist/                      # Qt Linguist
│   ├── qdoc/                          # QDoc documentation generator
│   ├── qdbus/                         # D-Bus tools
│   ├── uitools/                       # QUiLoader, UI loading utilities
│   ├── pixeltool/                     # Screen color picker
│   ├── kmap2qmap/                     # Keyboard map converter
│   ├── qtdiag/                        # Qt diagnostics tool
│   ├── qtplugininfo/                  # Plugin info utility
│   ├── qtattributionsscanner/         # License scanner
│   └── shared/                        # Shared tools code
```

## 6. Platform Plugins (in qtbase/src/plugins/platforms/)

```
plugins/platforms/
├── xcb/            # X11 via XCB (main Linux desktop)
├── wayland/        # Wayland compositor protocol
├── cocoa/          # macOS / Cocoa
├── windows/        # Native Windows (GDI)
├── eglfs/          # Embedded Linux (direct EGL/KMS)
├── linuxfb/        # Raw Linux framebuffer
├── ios/            # iOS
├── android/        # Android
├── offscreen/      # Headless/CI rendering
├── minimal/        # Minimal learning plugin
├── minimalegl/     # Minimal + EGL
├── direct2d/       # Windows Direct2D
├── directfb/       # DirectFB embedded
├── vnc/            # VNC remote desktop
├── wasm/           # WebAssembly
├── bsdfb/          # BSD framebuffer
├── haiku/          # Haiku OS
├── integrity/       # INTEGRITY RTOS
├── ohos/           # OpenHarmony
├── qnx/            # QNX
└── vkkhrdisplay/   # VK_KHR_display
```

## 7. Third-Party Dependencies (qtbase/src/3rdparty/)

| Library | Purpose |
|---------|---------|
| freetype | Font rasterization |
| harfbuzz-ng | OpenType shaping, ligatures, bidi |
| libpng | PNG image decoding |
| libjpeg | JPEG image decoding |
| zlib | Compression |
| pixman | Pixel manipulation, compositing |
| pcre2 | Regular expressions |
| double-conversion | IEEE 754 string conversion |
| sqlite | QML LocalStorage |
| tinycbor | CBOR serialization |
| dbus-ifaces | D-Bus XML interfaces |
| wayland | Wayland client protocol headers |
| xcb | XCB protocol headers |
| D3D12MemoryAllocator | DirectX 12 memory management |
| VulkanMemoryAllocator | Vulkan memory management |
| blake2/sha1/sha3/md5/md4 | Hashing utilities |
| easing | Easing curves for animations |
| emoji-segmenter | Emoji text segmentation |
| icc | ICC color profiles |

## 8. Module Dependency Summary

The module hierarchy forms a directed acyclic graph:

```
qtbase (foundation, no Qt deps)
    ├── qtdeclarative (QML/Quick)
    │       ├── qt3d
    │       ├── qtquick3d
    │       ├── qtcharts
    │       ├── qtdatavis3d
    │       ├── qtmultimedia
    │       ├── qtlocation
    │       └── ~20 more modules
    ├── qttools (depends on qtdeclarative)
    ├── qt5compat
    └── qtdoc
```

## 9. Key File Patterns

| Pattern | Meaning |
|---------|---------|
| `*.h` | Public header |
| `*_p.h` | Private header (implementation detail) |
| `*_p_p.h` | Private-to-private header |
| `*.cpp` | Implementation |
| `*.moc` | Precompiled moc file |
| `*.ui` | Qt Designer UI file |
| `*.qrc` | Qt resource file |
| `*.qmltypes` | QML type definition |
| `*.qbs` | Qbs build file (if present) |
| `CMakeLists.txt` | CMake build file |
| `dependencies.yaml` | Module Qt dependencies |
