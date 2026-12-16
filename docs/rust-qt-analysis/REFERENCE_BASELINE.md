# Reference Baseline — Qt 6 Development Branch

## 1. Repository State

| Property | Value |
|----------|-------|
| **Git Root** | `/home/igor/Dev/Qt/qt5` |
| **Current Branch** | `dev` |
| **HEAD Commit SHA** | `dd510b4e2d2553e13c94fd06cb85ea6bbdea6674` |
| **Commit Date** | 2026-12-09 13:14:20 +0200 |
| **Commit Message** | "Provisioning: Widen AppArmor profile for the rest of the BitBake tools" |
| **Working Tree Status** | Modified `.gitmodules` (one file modified) |
| **Remote** | `origin` → `git@github.com:Igisid/qt5.git` |

## 2. Submodule Configuration and Status

The repository uses a monorepo structure with submodules representing individual Qt repositories. Each submodule is tracked at a specific revision.

| Submodule | Commit SHA | Qt Repository | Notes |
|-----------|-----------|---------------|-------|
| `qt3d` | `ca60fe3507c5` | qt3d | v6.0.0-alpha1-1171-g... |
| `qt5compat` | `4bfbc38a4c51` | qt5compat | v6.1.0-alpha1-850-g... |
| `qtactiveqt` | `a4304aede584` | qtactiveqt | v6.7.0-beta1-454-g... |
| `qtbase` | `6c9dc8245a79` | qtbase | v6.12.0-beta1-3900-g... |
| `qtcanvaspainter` | `28fc248c9ef6` | qtcanvaspainter | 28fc248 |
| `qtcharts` | `815a523e4c1a` | qtcharts | v5.15.0-871-g... |
| `qtcoap` | `14e276a63bf5` | qtcoap | v6.7.0-beta1-385-g... |
| `qtconnectivity` | `f4c548a3e5c9` | qtconnectivity | v5.15.0-1628-g... |
| `qtdatavis3d` | `8d43d45adfc1` | qtdatavis3d | v5.15.0-814-g... |
| `qtdeclarative` | `175e0f99b4cf` | qtdeclarative | v6.0.0-beta5-19995-g... |
| `qtdoc` | `1f0cd2db3f90` | qtdoc | v6.0.0-beta5-3280-g... |
| `qtgraphs` | `a9514041faba` | qtgraphs | a9514041 |
| `qtgrpc` | `490b21d28ea9` | qtgrpc | 490b21d2 |
| `qthttpserver` | `74727cece1a1` | qthttpserver | remotes/origin/master-799-g... |
| `qtimageformats` | `787bf7e135ae` | qtimageformats | v6.7.0-beta1-425-g... |
| `qtlanguageserver` | `bb80c5643ed8` | qtlanguageserver | v6.7.0-beta1-401-g... |
| `qtlocation` | `19d3c1ce5632` | qtlocation | v5.15.0-1068-g... |
| `qtlottie` | `966b7e8322cf` | qtlottie | v5.15.0-861-g... |
| `qtmqtt` | `ebcd70f7f233` | qtmqtt | v5.15.0-743-g... |
| `qtmultimedia` | `14551ac4fc07` | qtmultimedia | v5.15.0-7094-g... |
| `qtnetworkauth` | `ba0e4a604e16` | qtnetworkauth | v6.7.0-beta1-551-g... |
| `qtopcua` | `2a2557c39c95` | qtopcua | v5.15.0-1022-g... |
| `qtopenapi` | `92fa15dfe5e7` | qtopenapi | remotes/origin/Hunyuan-382-g... |
| `qtpositioning` | `496bf6c98486` | qtpositioning | v5.15.0-1130-g... |
| `qtqa` | `342e15419e43` | qtqa | v6.12.0-beta2-144-g... |
| `qtquick3d` | `3d3bd4c6ef99` | qtquick3d | v6.0.0-beta5-3935-g... |
| `qtquick3dphysics` | `794e53760da6` | qtquick3dphysics | 794e537 |
| `qtquickeffectmaker` | `a88ebe1e61ee` | qtquickeffectmaker | a88ebe1 |
| `qtquicktimeline` | `3954c76ba56d` | qtquicktimeline | v6.0.0-beta5-792-g... |
| `qtremoteobjects` | `4448e3ff85ac` | qtremoteobjects | v5.15.0-952-g... |
| `qtrepotools` | `485a0e7e8026` | qtrepotools | v5.0.0-beta1-655-g... |
| `qtscxml` | `43fd1834a10b` | qtscxml | v5.15.0-935-g... |
| `qtsensors` | `280a29d615a7` | qtsensors | v5.15.0-807-g... |
| `qtserialbus` | `4d0a53bb9f4a` | qtserialbus | v6.7.0-beta1-413-g... |
| `qtserialport` | `3ce918585dbd` | qtserialport | v6.7.0-beta1-379-g... |
| `qtshadertools` | `aac4fc12ed2f` | qtshadertools | v6.7.0-beta1-419-g... |
| `qtspeech` | `39c3c740f29e` | qtspeech | v5.15.0-756-g... |
| `qtsvg` | `229e1dd741a2` | qtsvg | v6.7.0-beta1-790-g... |
| `qttasktree` | `c385948ce709` | qttasktree | remotes/origin/Hunyuan-213-g... |
| `qttools` | `e946398bfa9f` | qttools | v6.0.0-beta5-3693-ge... |
| `qttranslations` | `1906a413cb47` | qttranslations | v6.9.0-beta2-150-g... |
| `qtvirtualkeyboard` | `ad45ec432c6d` | qtvirtualkeyboard | v5.15.0-1049-g... |
| `qtwayland` | `14b1c72c640d` | qtwayland | v6.0.0-beta5-1673-g... |
| `qtwebchannel` | `17b38b4fc664` | qtwebchannel | v5.15.0-704-g... |
| `qtwebsockets` | `523df1b04eab` | qtwebsockets | v5.15.0-894-g... |
| `qtwebview` | `5c83fd3daf02` | qtwebview | v5.15.0-700-g... |

**Total submodules:** 45

## 3. Checkout Completeness

### What is checked out:
- **45 Qt submodules** (see table above)
- **Top-level build system** (CMakeLists.txt, configure, configure.json)
- **All standard Qt modules** from base to declarative, 3D, multimedia, location, tools, etc.

### Likely NOT checked out (not present in submodule list):
- Qt WebEngine (separate repository, not in this checkout)
- Qt Wayland (qtwayland is present but Qt Wayland Compositor may be in a separate repo)
- Qt Enterprise modules (commercial)

### Top-level directories:
```
qtbase          — Core Qt framework (C++/Qt)
qtdeclarative   — QML/Qt Quick (C++/QML)
qt3d            — 3D graphics engine (C++/QML)
qtmultimedia    — Multimedia framework (C++/QML)
qtlocation      — Positioning and maps (C++/QML)
qttools         — Developer tools (C++)
qt5compat       — Qt 5 compatibility layer (C++/QML)
qtshadertools   — Shader tools (C++)
qtquick3d       — Simplified 3D for Qt Quick (C++/QML)
qtserialport    — Serial port support (C++)
qtmqtt          — MQTT protocol (C++)
qtconnectivity  — Bluetooth and NFC (C++/QML)
... и ещё ~25 модулей
```

## 4. Toolchain Information

### Build System:
- **Primary:** CMake (minimum 3.16)
- **Legacy:** qmake (present in qtbase/qmake/ for backward compatibility)
- **Configuration:** configure/cmake-based feature system (`configure.json`, `QtFeature.cmake`)

### Code Generation Tools (in qtbase/src/tools/):
| Tool | Purpose | Language |
|------|---------|----------|
| `moc` | Meta Object Compiler | C++ |
| `uic` | User Interface Compiler | C++ |
| `rcc` | Resource Compiler | C++ |
| `syncqt` | Header synchronization | Perl |
| `qdbuscpp2xml` | D-Bus C++ to XML | C++ |
| `qdbusxml2cpp` | D-Bus XML to C++ | C++ |
| `qlalr` | LALR(1) parser generator | C++ |
| `qvkgen` | Vulkan wrapper generator | C++ |
| `tracegen` | Tracing code generator | C++ |
| `qtpaths` | Qt paths utility | C++ |
| `qtwaylandscanner` | Wayland protocol scanner | C++ |

## 5. Version Information

- **Major version:** Qt 6
- **Branch:** dev (development)
- **Approximate version:** Qt 6.13.0 alpha1 (based on submodule tag patterns)
- **qtbase version:** v6.12.0-beta1
- **qtdeclarative version:** v6.0.0-beta5
- **Build date context:** December 2026

## 6. License Files

The repository contains:
- `LICENSE.md` — Main license file
- `LICENSES/` — Directory with individual license texts
- `REUSE.toml` — REUSE specification for license metadata
- `qt_attribution.json` — Third-party attribution files in various modules

## 7. Key Source Paths

| Path | Content |
|------|---------|
| `qtbase/src/corelib/` | Qt Core — QObject, containers, strings, threading |
| `qtbase/src/gui/` | Qt Gui — painting, window system integration |
| `qtbase/src/widgets/` | Qt Widgets — QWidget hierarchy |
| `qtbase/src/network/` | Qt Network — networking primitives |
| `qtbase/src/tools/` | Code generation tools (moc, uic, rcc, syncqt) |
| `qtbase/cmake/` | CMake build helpers (~231 files) |
| `qtbase/src/3rdparty/` | Vendored third-party libraries (35+ directories) |
| `qtdeclarative/src/qml/` | QML engine, JS runtime |
| `qtdeclarative/src/quick/` | Qt Quick — QQuickItem, QQuickWindow, Scene Graph |
| `qtdeclarative/src/qmlcompiler/` | QML compiler (bytecode generation) |
