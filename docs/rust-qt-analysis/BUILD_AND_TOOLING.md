# Build and Tooling — Qt Build System Architecture

## 1. Build System Overview

Qt 6 uses a **pure CMake** build system (qmake is retained only for legacy projects). The build system is deeply integrated with CMake's modern features (3.16+).

### Top-Level Structure

```
/home/igor/Dev/Qt/qt5/
├── CMakeLists.txt                    # Top-level: sets up workspace
├── configure / configure.cmake       # Configuration entry point
├── configure.json                    # Feature definition file
├── cmake/                            # Shared CMake modules
└── [module]/                         # Each Qt module
    ├── CMakeLists.txt
    ├── configure.cmake               # Module-specific configuration
    ├── dependencies.yaml             # Qt module dependencies
    ├── cmake/                        # Module-specific CMake helpers
    ├── src/
    │   ├── [submodule]/CMakeLists.txt
    │   └── ...
    └── tests/
```

## 2. qtbase/CMakeLists.txt — The Foundation

### Source: `qtbase/CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.16)
include(.cmake.conf)                    # Version, policies
qt_internal_qtbase_run_autodetect()     # Auto-detect platform
include(cmake/QtBaseHelpers.cmake)      # QtBase-specific helpers
qt_internal_qtbase_build_repo()         # Main build function
```

The `qt_internal_qtbase_build_repo()` function:
1. Sets up build and global variables
2. Includes all CMake helpers
3. Defines feature configuration
4. Builds the Core module via `qt_internal_add_module()`
5. Adds plugins (platforms, styles, image formats)
6. Adds tools (moc, uic, rcc, syncqt)
7. Configures installation

## 3. CMake Helper Architecture

### Source: `qtbase/cmake/` (~231 files)

#### QtSetup.cmake — Entry Point

```cmake
# QtSetup.cmake
include(cmake/QtBuild.cmake)
include(cmake/QtBuildInternalsGenerate.cmake)
qt_internal_setup_build_and_global_variables()
qt_internal_include_all_helpers()
```

#### QtBuild.cmake — Build Configuration

```cmake
# QtBuild.cmake
function(qt_internal_setup_build_and_global_variables)
    # Set Qt major version (6)
    # Set Qt version components
    # Define Qt namespace (Qt6::)
    # Configure build type (Debug/Release/RelWithDebInfo)
    # Set up Qt-specific compiler flags
endfunction()
```

#### QtModuleHelpers.cmake — Module Definition

```cmake
# QtModuleHelpers.cmake
function(qt_internal_add_module module_name)
    # 1. Parse module definition
    # 2. Create library target
    # 3. Set up source files
    # 4. Configure dependencies (find_dependency)
    # 5. Enable AUTOMOC/AUTOUIC/AUTORCC
    # 6. Configure features (qt_feature)
    # 7. Configure plugins
    # 8. Generate headers (syncqt)
    # 9. Install targets and configs
endfunction()
```

#### QtPluginHelpers.cmake — Plugin Definition

```cmake
# QtPluginHelpers.cmake
function(qt_internal_add_plugin plugin_name)
    # 1. Create plugin library (BUILD_SHARED_LIBS → SHARED)
    # 2. Set QT_PLUGIN metadata
    # 3. Configure dependencies
    # 4. Install to plugin directory
endfunction()
```

#### QtAutogenHelpers.cmake — AUTOMOC Integration

```cmake
# QtAutogenHelpers.cmake
function(qt_autogen_tools_initial_setup target)
    # Enable AUTOMOC for target
    set_target_properties(${target} PROPERTIES
        AUTOMOC ON
        INTERFACE_QT_MAJOR_VERSION 6
    )
    # Wire up moc executable
    qt_enable_autogen_tool(${target} "moc" ON)
endfunction()
```

#### QtFeature.cmake — Feature Configuration System

```cmake
# QtFeature.cmake
qt_feature_module_begin(Core)
    qt_feature(QT_FEATURE_ssl ...
        PRIVATE
        CONDITION QT_FEATURE_ssl_tls
        AUTODETECT
        ENABLE
        DISABLE
        EMIT_IF Linux OR Windows
    )
qt_feature_module_end()
```

**Feature evaluation supports:**
- `QT_FEATURE_<name>` — evaluate another feature
- `TEST_<name>` — run compile test
- `ANDROID`, `IOS`, `LINUX`, `WINDOWS` — platform detection
- `AND`, `OR`, `NOT`, `STREQUAL` — boolean logic

## 4. Module Dependency Resolution

### dependencies.yaml Format

Each module has a `dependencies.yaml` describing Qt dependencies:

```yaml
# qtdeclarative/dependencies.yaml
dependencies:
  - name: qtbase
    condition: qtbase/dependencies.yaml
```

```yaml
# qtbase/dependencies.yaml (empty — base module)
dependencies: {}
```

### CMake Dependency Resolution

```cmake
# In QtPublicDependencyHelpers.cmake
function(_qt_internal_find_qt_dependencies target module)
    foreach(dep IN LISTS _qt_module_${module}_DEPENDENCIES)
        find_dependency(${dep} COMPONENTS ${${dep}_COMPONENTS})
    endforeach()
endfunction()
```

### Export Mechanism

Each module exports:
- `<Module>Config.cmake` — package configuration
- `<Module>Targets.cmake` — target definitions
- `<Module>Version.cmake` — version info
- `PluginConfig.cmake` — for plugins

Targets are exported with usage requirements:
```cmake
add_library(Qt6::Core ALIAS Core)
target_include_directories(Qt6::Core INTERFACE ${Qt6Core_INCLUDE_DIRS})
target_link_libraries(Qt6::Core INTERFACE ...)
```

## 5. Code Generation Tools

### 5.1 moc — Meta Object Compiler

**Source:** `qtbase/src/tools/moc/`

#### Files
| File | Purpose |
|------|---------|
| `main.cpp` | Entry point, CLI argument parsing |
| `preprocessor.cpp` | Custom C++ preprocessor (not system cpp) |
| `parser.cpp` | Lexical analysis and C++ parsing |
| `moc.cpp` | Core logic: find Q_OBJECT, extract signals/slots |
| `generator.cpp` | Generate C++ code |
| `cbordevice.h` | JSON output device |

#### What MOC Does

1. **Preprocessing:** Own C++ preprocessor (handles includes, macros)
2. **Lexical analysis:** Tokenizes C++ code
3. **Parsing:** Builds AST-like structure
4. **Q_OBJECT detection:** Finds classes with Q_OBJECT, Q_GADGET, Q_NAMESPACE
5. **Signal/slot extraction:** Finds signals, slots, Q_INVOKABLE methods
6. **Property extraction:** Finds Q_PROPERTY declarations
7. **Enum extraction:** Finds Q_ENUM, Q_FLAG declarations

#### Output

For `MyClass : public QObject { Q_OBJECT; Q_SIGNAL void foo(int); Q_SLOT void bar(); }`:

```cpp
// Generated moc_myclass.cpp
Q_STATIC_CONST_FUNCTION const struct { ... } qt_meta_data_MyClass = { ... };

const QMetaObject MyClass::staticMetaObject = {
    ...
    .d = {
        ...
        .stringdata = qt_staticMetaObjectStrings,
        .data = qt_staticMetaObjectData,
        .metaTypes = qt_staticMetaObjectMetaTypes,
        .superdata = &QObject::staticMetaObject,
        .static_metacall = qt_staticMetaObjectMetacall,
    }
};
```

#### JSON Output (AUTOMOC)

```bash
moc --output-json MyClass.h > moc.json
```
JSON contains:
- Class names and inheritance
- Signal/slot signatures
- Property definitions
- Meta-type declarations

### 5.2 uic — User Interface Compiler

**Source:** `qtbase/src/tools/uic/`

#### Files
| File | Purpose |
|------|---------|
| `driver.cpp` | Main driver, coordinates parsing and generation |
| `uic.cpp` | UI file parsing (XML via QXmlStreamReader) |
| `ui4.cpp` | DOM model for UI files |
| `cpp/cppwrite*.cpp` | C++ code generation |
| `python/pythonwrite*.cpp` | Python code generation |
| `treewalker.cpp` | DOM tree traversal |
| `validator.cpp` | UI file validation |

#### What UIC Does

1. Parses XML `.ui` files
2. Extracts widgets, layouts, actions, button groups
3. For custom widgets: embeds include headers
4. Generates C++ header with `setupUi()` method

#### Output

For `.ui` file:
```cpp
// ui_mywindow.h
namespace Ui {
    class MyWindow : public QMainWindow {
        Q_OBJECT
    public:
        void setupUi(QMainWindow *W) { ... }
    private:
        QLineEdit *lineEdit;
        QPushButton *pushButton;
    };
}
```

### 5.3 rcc — Resource Compiler

**Source:** `qtbase/src/tools/rcc/`

#### What RCC Does

1. Parses XML `.qrc` files
2. Reads all files listed in `<qresource>` sections
3. Compresses files (zlib by default, zstd optional)
4. Deduplicates files with identical content (SHA-256 hashing)
5. Generates C++ code with embedded resources

#### Output

```cpp
// Generated resource.qrc.cpp
namespace {
    const unsigned char qt_resource_data[] = {
        // Compressed file data
    };
    const unsigned char qt_resource_name[] = {
        // File names
    };
    const unsigned char qt_resource_struct[] = {
        // Resource tree structure
    };
}
```

### 5.4 syncqt — Header Synchronization

**Source:** `qtbase/src/tools/syncqt/main.cpp`

#### What syncqt Does

1. Creates header directory structure in build directory
2. Generates CamelCase aliases for install directory
3. Creates forwarding headers for framework builds
4. Filters QPA, RHI, SSG, SPI headers into subdirectories
5. Generates version files (`qt<module>version.h`)
6. Generates linker version scripts

#### Header Forwarding

```
# Original:
#include <QtGui/qwindow.h>

# syncqt generates:
#include <QWindow>              # CamelCase alias
# And forwarding header:
// qwindow.h → #include <QtGui/QWindow>
```

### 5.5 qmltyperegistrar — QML Type Registrar

**Source:** `qtdeclarative/src/qmltyperegistrar/`

#### What It Does

1. Processes JSON metadata about QML types (from moc/qmltc extraction)
2. Generates C++ code for type registration
3. Handles module metadata (URI, version, past versions)
4. Generates `qt_qml_type_registration.cpp`

#### Input

JSON files from moc:
```json
{
    "typeName": "MyType",
    "typeData": { ... },
    "module": "MyModule",
    "version": [1, 0]
}
```

#### Output

```cpp
// Generated registration code
static constexpr QtPrivate::QValueArray<const QtPrivate::QMetaTypeInterface *> types = {
    &MyType::staticMetaType,
    &AnotherType::staticMetaType,
};

extern "C" int qt_register_types_MyModule() {
    qmlRegisterModule(1, 0, "MyModule");
    qt_qml_register_types_MyModule();
    return 1;
}
```

### 5.6 qlalr — LALR(1) Parser Generator

**Source:** `qtbase/src/tools/qlalr/`

#### What It Does

Generates LALR(1) parser tables from grammar specification:
- Input: grammar file with terminals, non-terminals, productions
- Output: C++ parser with parse table and reduce/shift actions

Used by:
- qtmqtt (MQTT protocol parser)
- qmlparser (QML grammar)

### 5.7 qvkgen — Vulkan Wrapper Generator

**Source:** `qtbase/src/tools/qvkgen/`

#### What It Does

Generates Vulkan wrapper code from XML specification:
- Input: Vulkan XML registry
- Output: C++ wrapper functions

### 5.8 qtpaths — Qt Paths Utility

**Source:** `qtbase/src/tools/qtpaths/`

#### Purpose

Provides command-line access to Qt paths:
```bash
qtpaths --platform linuxwayland
qtpaths --plugin-dir
qtpaths --qml-imports
```

### 5.9 qdbuscpp2xml / qdbusxml2cpp

**Source:** `qtbase/src/tools/qdbus/`

#### qdbuscpp2xml

Generates D-Bus XML interface from C++ header with QDBusAdaptor:
```bash
qdbuscpp2xml -M MyClass.h -o MyClass.xml
```

#### qdbusxml2cpp

Generates C++ proxy/adaptor from D-Bus XML:
```bash
qdbusxml2cpp service.xml -c ServiceInterface
# Generates: serviceinterface.h + serviceinterface.cpp
```

## 6. Plugin System

### Runtime Plugin Loading

**Source:** `qtbase/src/corelib/plugin/qplugin.h`

#### Q_PLUGIN_METADATA

```cpp
#define Q_PLUGIN_METADATA(x) \
    QT_ANNOTATE_CLASS(qt_plugin_metadata, x)
```

Stores JSON metadata in ELF/DARWIN/MSVC section:
```json
{
    "IID": "org.qt-project.Qt.QPlatformIntegrationFactoryInterface.5.3",
    "version": 393472
}
```

#### QFactoryLoader

```cpp
// Discovers plugins at runtime:
QFactoryLoader loader(
    "org.qt-project.Qt.QFactoryInterface",
    ":/plugins"
);
foreach (void *instance, loader) {
    // Load factory
}
```

### Static Plugin Loading

```cpp
// In qmain.cpp or main entry point:
Q_IMPORT_PLUGIN(QXcbIntegrationPlugin)
```

Generates static initialization object:
```cpp
struct QStaticPlugin {
    const QConstant<QtPrivate::QPluginMetadata> metadata;
    QObject *create(const QString &, const QConstant<QTypeId> *);
};
static QStaticPlugin const_instance;
```

### CMake Plugin Infrastructure

```cmake
# QtPublicPluginHelpers.cmake
qt_internal_add_plugin(XcbPlatform
    PLUGIN_TYPE "platforms"
    PLUGIN_NAME "qxcb"
    TARGET_NAME Qt6::QXcbPlugin
    SOURCES main.cpp
    DEPENDS Qt::Gui Qt::Core
)
```

Generates `PluginConfig.cmake`:
```cmake
# Qt6::QXcbPlugin plugin configuration
set(QT_PLUGINS_xcb_platform ON)
```

## 7. AUTOMOC System

### How AUTOMOC Works

1. **CMake detects Q_OBJECT:** When `AUTOMOC` is enabled on a target, CMake scans sources for `Q_OBJECT` macro
2. **Moc files are generated:** For each header with `Q_OBJECT`, moc generates `.moc` file
3. **Compilation:** Generated `.moc` files are compiled and linked
4. **Meta-object data:** `staticMetaObject` is linked into the binary

### CMake AUTOMOC Properties

```cmake
set_target_properties(MyTarget PROPERTIES
    AUTOMOC ON              # Enable AUTOMOC
    AUTOUIC ON              # Enable AUTOUIC
    AUTORCC ON              # Enable AUTORCC
)
```

### Generated Files Location

```
build/
└── src/
    └── mymodule/
        └── autogen/
            ├── moc_predefs.h       # Preprocessed Qt headers
            ├── moc_myclass.cpp     # Generated moc code
            ├── moc_other.cpp       # ...
            └── MOC_DEPENDENCIES    # Dependency tracking
```

## 8. Feature Configuration

### Source: `qtbase/cmake/QtFeature.cmake`

#### Feature Definition

```cmake
qt_feature(QT_FEATURE_network
    PUBLIC
    CONDITION NOT ANDROID AND NOT IOS
)

qt_feature(QT_FEATURE_ssl
    PRIVATE
    CONDITION QT_FEATURE_ssl_tls
    AUTODETECT
    ENABLE IF OpenSSL
    DISABLE IF NOT OpenSSL
)
```

#### Feature Evaluation

Features are evaluated during CMake configuration:
1. `AUTODETECT`: Run compile test (e.g., check for OpenSSL headers)
2. `CONDITION`: Evaluate CMake expression
3. `ENABLE/DISABLE`: Force feature on/off
4. `EXCLUSIVE_GROUP`: Only one of mutually exclusive options

#### Generated Macros

```cpp
// qtconfig.h (generated)
#define QT_FEATURE_network 1
#define QT_FEATURE_ssl 1
#define QT_FEATURE_ssl_tls 0
```

Used in code:
```cpp
#if QT_FEATURE_ssl
    // SSL-specific code
#endif
```

## 9. Installation Layout

### Typical Qt Installation

```
/usr/lib/qt6/                          # Installation root
├── bin/
│   ├── moc                            # Meta Object Compiler
│   ├── uic                            # User Interface Compiler
│   ├── rcc                            # Resource Compiler
│   ├── qtpaths                        # Qt paths utility
│   └── qmltyperegistrar               # QML type registrar
├── lib/
│   ├── libQt6Core.so                  # Core library
│   ├── libQt6Gui.so                   # GUI library
│   ├── libQt6Widgets.so               # Widgets library
│   └── cmake/
│       ├── Qt6/
│       │   ├── Qt6Config.cmake        # find_package(Qt6)
│       │   ├── Qt6Targets.cmake       # Target definitions
│       │   └── Qt6VersionlessTargets.cmake
│       └── Qt6Core/
│           ├── Qt6CoreConfig.cmake
│           └── Qt6CoreTargets.cmake
├── include/Qt6/
│   ├── QtCore/
│   │   ├── qobject.h
│   │   └── ...
│   ├── QtGui/
│   └── QtWidgets/
├── plugins/
│   ├── platforms/
│   │   ├── libqxcb.so
│   │   ├── libqwayland-egl.so
│   │   └── ...
│   ├── styles/
│   │   ├── libqfusion.so
│   │   └── ...
│   └── imageformats/
│       ├── libqpng.so
│       └── ...
└── qml/
    ├── Qt/
    ├── QtQuick/
    └── ...
```

## 10. Build Types and Profiles

### Build Types

| Type | CMAKE_BUILD_TYPE | Qt Debug Flags |
|------|------------------|---------------|
| Debug | `Debug` | `-g -DQT_DEBUG` |
| Release | `Release` | `-O3` |
| RelWithDebInfo | `RelWithDebInfo` | `-O2 -g` |
| MinSizeRel | `MinSizeRel` | `-Os` |

### Platform Profiles

```cmake
# Detected during configuration:
QT_PLATFORM: Linux
QT_OS: Linux
QT_HOST_OS: Linux
QT_ARCH: x86_64
QT_COMPILER: GNU (GCC version)
QT_QMAKE_EXECUTABLE: (not needed, pure CMake)
```

## 11. Build Sequence

```
1. configure.cmake / CMakeLists.txt
       ↓
2. cmake/.cmake.conf (version, policies)
       ↓
3. qtbase/cmake/QtSetup.cmake (global setup)
       ↓
4. qtbase/cmake/QtFeature.cmake (feature evaluation)
       ↓
5. qtbase/src/corelib/CMakeLists.txt (Core module)
       ├── Source file enumeration
       ├── Dependency resolution (find_dependency)
       ├── AUTOMOC setup
       ├── syncqt header generation
       └── Install configuration
       ↓
6. qtbase/src/gui/CMakeLists.txt (Gui module, depends on Core)
       ↓
7. qtbase/src/widgets/CMakeLists.txt (Widgets, depends on Gui)
       ↓
8. qtbase/src/plugins/platforms/*/CMakeLists.txt (Platform plugins)
       ↓
9. qtbase/src/tools/CMakeLists.txt (Build tools: moc, uic, rcc)
       ↓
10. QtPostProcess.cmake
    ├── Generate Dependencies.cmake
    ├── Generate PluginConfig.cmake
    └── Generate QtBuildInternalsExtra.cmake
```

## 12. Key Findings for Rust Reimplementation

### What Must Be Reproduced

| Tool | Language | Must Reimplement? | Alternative |
|------|----------|-------------------|-------------|
| **moc** | C++ | **Yes** — generates C++ code for Q_OBJECT | Compatible moc in Rust, or compatible binary |
| **uic** | C++ | **Maybe** — generates `setupUi()` | Can be reimplemented or wrapped |
| **rcc** | C++ | **Maybe** — embeds resources | Can be reimplemented in Rust |
| **syncqt** | Perl | **Yes** — header synchronization | Reimplement in Rust |
| **qmltyperegistrar** | C++ | **Yes** — QML type registration | Must be compatible with QML engine |
| **qlalr** | C++ | **Maybe** — parser generation | Can use existing parser generator |
| **qdbusxml2cpp** | C++ | **Maybe** — D-Bus codegen | Can be reimplemented |

### Build System Compatibility

The primary compatibility goal is **CMake workflow preservation**. This means:

1. **Headers** must be discoverable in standard Qt paths
2. **CMake targets** (`Qt6::Core`, `Qt6::Gui`) must exist and work
3. **AUTOMOC** must work — either by providing compatible moc or wrapping moc
4. **Plugin discovery** must work — plugins in expected paths
5. **QML imports** must be discoverable — QML module files in expected paths

### Critical Compatibility Requirements

| Requirement | Impact |
|------------|--------|
| `moc` output must be identical | C++ applications compile and link |
| Header layout must match | `#include <QtCore/qobject.h>` works |
| CMake config files must match | `find_package(Qt6 COMPONENTS Core)` works |
| Plugin directory structure | Runtime plugin loading works |
| QML module structure | `import QtQuick 2.15` works |
| Library naming (`libQt6Core.so`) | Linking works |
| Export macros (`QT_CORE_EXPORT`) | Symbols are exported correctly |
