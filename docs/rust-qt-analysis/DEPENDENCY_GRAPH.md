# Dependency Graph — Qt 6 Module Dependencies

## 1. Module Dependency Graph (Mermaid)

```mermaid
graph TD
    subgraph Foundation["🔷 Foundation (No Qt Dependencies)"]
        QtBase["qtbase\nCore + Gui + Widgets + Network + SQL\nDBus + Concurrent + Test + XML + PrintSupport"]
        QtRepoTools["qtrepotools\nRepo maintenance tools"]
    end

    subgraph ExternalDeps["External Dependencies"]
        Freetype["freetype\nFont rasterizer"]
        HarfBuzz["harfbuzz\nOpenType shaping"]
        Pixman["pixman\nPixel operations"]
        PCRE2["pcre2\nRegex"]
        DoubleConv["double-conversion\nNumber↔string"]
        Zlib["zlib\nCompression"]
        LibPNG["libpng\nPNG format"]
        LibJPEG["libjpeg\nJPEG format"]
        OpenSSL["OpenSSL\nTLS/SSL"]
        SQLite["sqlite\nLocalStorage"]
        DBus["libdbus\nD-Bus messaging"]
        GLSLang["glslang\nGLSL compiler"]
        SPIRVCross["SPIRV-Cross\nSPIRV → GLSL/HLSL"]
    end

    subgraph Declarative["🔶 Declarative (QtQuick/QML)"]
        QtDeclarative["qtdeclarative\nQML Engine + Qt Quick"]
        QtQuickControls["qtdeclarative/quicktemplates\nQuick Controls"]
        QtQuickLayouts["qtdeclarative/quicklayouts\nQuick Layouts"]
        QtQuickDialogs["qtdeclarative/quickdialogs\nQuick Dialogs"]
        QtQuickWidgets["qtdeclarative/quickwidgets\nQQuickWidget"]
        QtQuickVectorImage["qtdeclarative/quickvectorimage\nSVG in Quick"]
    end

    subgraph Tools["🔧 Tools"]
        QtTools["qttools\nDesigner + Assistant + Linguist + QDoc"]
        QtTranslator["qttranslations\nTranslation files"]
        QtDoc["qtdoc\nDocumentation"]
        QtQA["qtqa\nQA tools"]
    end

    subgraph Compat["🔄 Compatibility"]
        Qt5Compat["qt5compat\nQt 5 compatibility + Graphical Effects"]
        QtActiveQt["qtactiveqt\nWindows ActiveQt/COM"]
    end

    subgraph Platform["🖥️ Platform"]
        QtWayland["qtwayland\nWayland client + compositor"]
        QtVirtualKB["qtvirtualkeyboard\nVirtual keyboard"]
    end

    subgraph NetworkProto["🌐 Network Protocols"]
        QtNetworkAuth["qtnetworkauth\nOAuth"]
        QtWebSocket["qtwebsockets\nWebSocket"]
        QtWebChannel["qtwebchannel\nWebChannel IPC"]
        QtHTTPServer["qthttpserver\nHTTP server"]
        QtMQTT["qtmqtt\nMQTT"]
        QtCoAP["qtcoap\nCoAP"]
        QtGRPC["qtgrpc\ngRPC + Protocol Buffers"]
        QtOPC UA["qtopcua\nOPC UA"]
        QtOpenAPI["qtopenapi\nOpenAPI"]
    end

    subgraph Industrial["⚙️ Industrial / Embedded"]
        QtSerialPort["qtserialport\nSerial ports"]
        QtSerialBus["qtserialbus\nCAN + Modbus"]
        QtSensors["qtsensors\nDevice sensors"]
        QtRemoteObjects["qtremoteobjects\nRemote objects IPC"]
        QtSCXML["qtscxml\nSCXML state machines"]
    end

    subgraph Media["🎬 Media"]
        QtMultimedia["qtmultimedia\nAudio/Video playback"]
        QtSpeech["qtspeech\nText-to-speech"]
    end

    subgraph Visual["📊 Visualization"]
        QtCharts["qtcharts\nCharts (2D)"]
        QtDataViz3D["qtdatavis3d\n3D Data Visualization"]
        QtGraphs["qtgraphs\n2D/3D Graphs"]
        QtCanvasPainter["qtcanvaspainter\nCanvas 2D painter"]
    end

    subgraph Maps["🗺️ Maps & Location"]
        QtPositioning["qtpositioning\nGPS + Satellite positioning"]
        QtLocation["qtlocation\nMaps + POI + Routing"]
    end

    subgraph IoT["📡 IoT"]
        QtConnectivity["qtconnectivity\nBluetooth + NFC"]
    end

    subgraph 3D["🎮 3D Graphics"]
        QtShaderTools["qtshadertools\nShader compilation\n(glslang + SPIRV-Cross)"]
        Qt3D["qt3d\n3D graphics engine"]
        QtQuick3D["qtquick3d\nSimplified 3D for Quick"]
        QtQuick3DPhysics["qtquick3dphysics\n3D Physics"]
        QtQuickEffectMaker["qtquickeffectmaker\nEffect maker tool"]
        QtQuickTimeline["qtquicktimeline\nQML timeline"]
        QtLottie["qtlottie\nLottie animations"]
    end

    subgraph Imaging["🖼️ Imaging"]
        QtImageFormats["qtimageformats\nImage format plugins"]
        QtSVG["qtsvg\nSVG rendering"]
        QtLottie["qtlottie\nLottie JSON animations"]
    end

    %% External → Foundation
    Freetype --> QtBase
    HarfBuzz --> QtBase
    Pixman --> QtBase
    PCRE2 --> QtBase
    DoubleConv --> QtBase
    Zlib --> QtBase
    LibPNG --> QtBase
    LibJPEG --> QtBase
    OpenSSL --> QtBase
    SQLite --> QtDeclarative
    DBus --> QtBase
    GLSLang --> QtShaderTools
    SPIRVCross --> QtShaderTools

    %% Foundation → Everything
    QtBase --> QtDeclarative
    QtBase --> QtTools
    QtBase --> Qt5Compat
    QtBase --> QtActiveQt
    QtBase --> QtWayland
    QtBase --> QtVirtualKB

    %% Foundation → Network Protocols
    QtBase --> QtNetworkAuth
    QtBase --> QtWebSocket
    QtBase --> QtWebChannel
    QtBase --> QtHTTPServer
    QtBase --> QtMQTT
    QtBase --> QtCoAP
    QtBase --> QtGRPC
    QtBase --> QtOPC UA
    QtBase --> QtOpenAPI

    %% Foundation → Industrial
    QtBase --> QtSerialPort
    QtBase --> QtSerialBus
    QtBase --> QtSensors
    QtBase --> QtRemoteObjects
    QtBase --> QtSCXML

    %% Foundation → Imaging
    QtBase --> QtImageFormats
    QtBase --> QtSVG

    %% Declarative chain
    QtDeclarative --> QtQuickControls
    QtDeclarative --> QtQuickLayouts
    QtDeclarative --> QtQuickDialogs
    QtDeclarative --> QtQuickWidgets
    QtDeclarative --> QtQuickVectorImage

    %% Tools dependencies
    QtTools --> QtDeclarative
    QtTools --> QtBase
    QtTranslator --> QtTools
    QtDoc --> QtBase
    QtQA --> QtBase

    %% Compat
    Qt5Compat --> QtDeclarative

    %% Platform
    QtWayland --> QtDeclarative
    QtVirtualKB --> QtDeclarative

    %% Network Protocols dependencies
    QtWebSocket --> QtHTTPServer
    QtGRPC --> QtDeclarative
    QtWebChannel --> QtDeclarative

    %% Industrial
    QtSerialBus --> QtSerialPort
    QtSensors --> QtDeclarative
    QtRemoteObjects --> QtDeclarative
    QtSCXML --> QtDeclarative

    %% Media
    QtMultimedia --> QtDeclarative
    QtSpeech --> QtMultimedia
    QtSpeech --> QtDeclarative

    %% Visual
    QtCharts --> QtDeclarative
    QtDataViz3D --> QtDeclarative
    QtGraphs --> QtCanvasPainter
    QtGraphs --> QtDeclarative
    QtCanvasPainter --> QtDeclarative
    QtCanvasPainter --> QtShaderTools

    %% Maps
    QtPositioning --> QtDeclarative
    QtPositioning --> QtNetworkAuth
    QtLocation --> QtPositioning
    QtLocation --> QtDeclarative

    %% IoT
    QtConnectivity --> QtDeclarative

    %% 3D
    QtShaderTools --> Qt3D
    QtShaderTools --> QtQuick3D
    Qt3D --> QtDeclarative
    Qt3D --> QtMultimedia
    QtQuick3D --> QtShaderTools
    QtQuick3D --> QtDeclarative
    QtQuick3DPhysics --> QtQuick3D
    QtQuick3DPhysics --> QtDeclarative
    QtQuickEffectMaker --> QtDeclarative
    QtQuickTimeline --> QtDeclarative
    QtLottie --> QtQuickTimeline
    QtLottie --> QtDeclarative
```

## 2. Critical Dependency Chain

The implementation must follow this critical path order:

```
Phase 1: Foundation
  qtbase/src/corelib → Qt Core
       ↓
Phase 2: Platform + GUI
  qtbase/src/gui + QPA → Qt Gui
       ↓
Phase 3: Network + I/O
  qtbase/src/network + sql + io → Qt Network/SQL
       ↓
Phase 4: UI Foundation
  qtbase/src/widgets (optional first) → Qt Widgets
  qtdeclarative/src/qml → QML Engine
       ↓
Phase 5: Quick + Rendering
  qtdeclarative/src/quick → Qt Quick
  qtshadertools → Shader Tools
       ↓
Phase 6: Advanced UI
  qtdeclarative/src/quicktemplates → Quick Controls
  qtdeclarative/src/quicklayouts → Quick Layouts
       ↓
Phase 7: Domain Modules
  qt3d, qtmultimedia, qtlocation, qtcharts, etc.
```

## 3. Internal Dependency Map (Within qtbase)

```mermaid
graph LR
    subgraph qtbase_src
        Core["corelib\nFoundation"]
        Gui["gui\nWindow/Paint/Font"]
        Widgets["widgets\nQWidget hierarchy"]
        Network["network\nTCP/HTTP/SSL"]
        SQL["sql\nDatabase"]
        DBus["dbus\nD-Bus"]
        Concurrent["concurrent\nParallelism"]
        TestLib["testlib\nTesting"]
        XML["xml\nSAX/DOM"]
        PrintSupport["printsupport\nPrinting"]
        Entry["entrypoint\nApp startup"]
    end

    Core --> Gui
    Core --> Network
    Core --> SQL
    Core --> DBus
    Core --> Concurrent
    Core --> TestLib
    Core --> XML
    Core --> PrintSupport

    Gui --> Widgets
    Gui --> PrintSupport

    Network --> SQL
    Network --> DBus

    Widgets --> PrintSupport

    Widgets --> Entry
    Gui --> Entry
    Network --> Entry
    SQL --> Entry
```

## 4. Within-Core Dependencies

```mermaid
graph TD
    subgraph qtbase_src_corelib
        Global["global/\nqglobal.h\nqcompilerdetection.h\nqlogging.h\nqflags.h\nqtypetraits.h"]
        Containers["containers/\nQList\nQVector\nQHash\nQMap\nQSet\nQArray"]
        Text["text/\nQString\nQByteArray\nQStringView\nQTextStream"]
        Character["character/\nQChar\nQTextCodec\nQUTFCodec"]
        Kernel["kernel/\nQObject\nQMetaObject\nQMetaType\nQProperty"]
        Event["event/\nQEvent\nQCoreApplication\nQEventLoop\nQTimer"]
        Thread["thread/\nQThread\nQMutex\nQAtomic\nQSemaphore"]
        Time["time/\nQDate\nQTime\nQDateTime"]
        IO["io/\nQIODevice\nQFile\nQDir\nQBuffer"]
        Serialization["serialization/\nQJsonDocument\nQJsonArray\nQJsonObject"]
        Plugin["plugin/\nQPluginLoader\nQFactoryLoader"]
        Tools["tools/\nQSettings\nQDebug\nQDataStream"]
        Algorithm["algorithm/\nQAlgorithm\nQNumeric"]
        XML["xml/\nQXmlStreamReader\nQXmlStreamWriter"]
        JNI["jni/\nJNI bridge"]
    end

    Global --> Containers
    Global --> Kernel
    Global --> Thread

    Containers --> Text
    Text --> Character

    Kernel --> Global
    Kernel --> Containers
    Kernel --> Time

    Event --> Kernel
    Event --> Thread
    Event --> Containers

    Thread --> Global
    Thread --> Containers

    IO --> Global
    IO --> Containers
    IO --> Text

    Serialization --> Containers
    Serialization --> Text

    Plugin --> Global
    Plugin --> IO

    Tools --> IO
    Tools --> Global
    Tools --> Text

    Algorithm --> Global

    XML --> IO
    XML --> Text
    XML --> Containers

    JNI --> Thread
    JNI --> Kernel
```

## 5. Cross-Module Type Dependencies

### Types shared across modules:
| Type | Used In | Notes |
|------|---------|-------|
| `QString` | All modules | Primary string type |
| `QByteArray` | All modules | Byte array, C interop |
| `QObject*` | Core, Gui, Network, QML, 3D | Base class for managed objects |
| `QVariant` | Core, QML, SQL | Generic value container |
| `QUrl` | Network, QML, Location | URL handling |
| `QDateTime` | Core, Multimedia, Location | Time handling |
| `QJsonDocument` | Network, QML, WebChannel | JSON serialization |
| `QRegularExpression` | Core, Network | Pattern matching |
| `QMetaObject` | Core, QML, 3D, Quick | Meta-object introspection |
| `QPointer<QObject>` | All QObject modules | Safe QObject pointer |
| `QThread` | Core, Network, QML | Threading |
| `QMutex` | Core, Network, all | Synchronization |
| `QAbstractSocket` | Network, MQTT, WebSockets | Socket abstraction |
| `QPainter` | Gui, Widgets, SVG, Charts | 2D painting |
| `QImage` | Gui, SVG, Charts, ImageFormats | Image data |
| `QFont` | Gui, Widgets, Text | Font handling |
| `QWindow` | Gui, Quick, 3D | Window abstraction |
| `QQuickItem` | Quick, 3D, Charts, Controls | UI element base |
| `QSGNode` | Quick, 3D | Scene graph node |

## 6. Implementation Priority by Dependency Depth

| Depth | Modules | Priority |
|-------|---------|----------|
| 0 (none) | Qt Core | P0 — Must implement first |
| 1 | Qt Gui, Qt Network, Qt SQL, Qt DBus | P1 |
| 2 | Qt Widgets, Qt QML, Qt Concurrent, Qt Test, Qt XML | P2 |
| 3 | Qt Quick, Qt ShaderTools, Qt WebSockets, Qt WebChannel | P3 |
| 4 | Qt Quick Controls, Qt Quick Layouts, Qt SVG, Qt ImageFormats | P4 |
| 5 | Qt 3D, Qt Multimedia, Qt Location, Qt Charts, Qt SerialPort | P5 |
| 6+ | Remaining modules | P6 — Optional, depends on demand |

## 7. Platform-Specific Dependency Trees

```
Platform Abstraction Layer:
├── QPA (Qt Platform Abstraction)
│   ├── Linux/X11 (xcb platform plugin)
│   │   ├── libxcb (system or bundled headers)
│   │   ├── libX11 (system)
│   │   ├── libXrender (system)
│   │   ├── libXcomposite (system)
│   │   └── libXcursor (system)
│   ├── Linux/Wayland (wayland platform plugin)
│   │   ├── libwayland-client (system)
│   │   ├── libinput (system)
│   │   └── libdrm (system)
│   ├── macOS (cocoa platform plugin)
│   │   ├── Cocoa framework
│   │   ├── AppKit framework
│   │   ├── Foundation framework
│   │   └── CoreGraphics framework
│   ├── Windows (windows platform plugin)
│   │   ├── User32.dll
│   │   ├── Gdi32.dll
│   │   ├── Comctl32.dll
│   │   └── Dwmapi.dll
│   ├── Embedded (eglfs)
│   │   ├── EGL (system)
│   │   ├── GBM (system)
│   │   └── DRM/KMS (kernel)
│   ├── iOS (ios platform plugin)
│   ├── Android (android platform plugin)
│   └── WebAssembly (wasm platform plugin)
```

## 8. Tool Dependencies for Build

```
Build System:
├── CMake 3.16+
├── moc (Meta Object Compiler)
│   └── Used by: All modules with Q_OBJECT classes
├── uic (User Interface Compiler)
│   └── Used by: Widgets-based projects
├── rcc (Resource Compiler)
│   └── Used by: All modules
├── syncqt (Header Synchronizer)
│   └── Used by: All modules (header export)
├── qmltyperegistrar
│   └── Used by: Qt Declarative
├── qlalr (Parser Generator)
│   └── Used by: qtmqtt (protocol parser)
├── qvkgen (Vulkan Generator)
│   └── Used by: Qt Gui (Vulkan wrappers)
└── qtpaths (Path Utility)
    └── Used by: Build system
```
