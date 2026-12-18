# Qt Core Static and Dynamic Distribution

This document describes the two supported distribution formats of the Rust
Qt Core reimplementation. Both formats are built from the **same** C++
compatibility sources (`rust-qt/cpp/qtcore/src/*.cpp`) and the **same**
Cargo-produced Rust staticlib (`libqt_core.a`). There is no second Rust
implementation to keep in sync.

## 1. Build options

| Option | Default | Meaning |
|---|---|---|
| `QTRUST_BUILD_SHARED` | `ON` | Build `QTRust::CoreShared` / `libqtrust_qtcore.so.1.0.0` |
| `QTRUST_BUILD_STATIC` | `ON` | Build `QTRust::CoreStatic` / `libqtrust_qtcore.a` |
| `QTRUST_BUILD_REFERENCE_EXAMPLES` | `ON` | Build the permanent example in the selected format(s) |
| `QTRUST_CARGO_PROFILE` | `debug`/`release` (from `CMAKE_BUILD_TYPE`) | Cargo profile used for the single embedded Rust runtime |
| `QTRUST_FORCE_WHOLE_ARCHIVE_FALLBACK` | `OFF` | Use raw whole-archive flags for the shared library on CMake 3.24+ |

At least one of the two format options must be `ON`. An executable must link
**only one** of `QTRust::CoreShared` and `QTRust::CoreStatic`; linking both
would create two independent QMetaType/QObject registries in one process.

```bash
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release \
      -DQTRUST_BUILD_SHARED=ON -DQTRUST_BUILD_STATIC=ON
cmake --build build/rust-qt --parallel
ctest --test-dir build/rust-qt --output-on-failure
```

Incremental builds are supported: a change to any Rust source rebuilds the
Cargo archive through the `QtRustLibs` custom target, marks one C++ object of
the static library stale (via `OBJECT_DEPENDS`), and re-runs both the shared
link and the static archive merge.

## 2. CMake targets

| Target | Type | Output | Consumers link |
|---|---|---|---|
| `QTRust::CoreShared` | `SHARED` (imported after install) | `libqtrust_qtcore.so.1.0.0` (+ `.so.1`, `.so`) | shared consumers |
| `QTRust::CoreStatic` | `STATIC` (imported after install) | `libqtrust_qtcore.a` | static consumers |
| `QTRust::Core` | compatibility `INTERFACE` target | forwards to the shared target when available, otherwise to the static target | legacy consumers only |

The shared target keeps the internal build name `qtrust_qtcore`; the exported
name is `CoreShared`. The static target has the internal build name
`qtrust_qtcore_static` and exported name `CoreStatic`.

Public dependencies: C++20 (`cxx_std_20`) and the installed include directory
for both targets; `Threads::Threads` and `${CMAKE_DL_LIBS}` are PUBLIC on the
static target because the Rust runtime needs them in the final executable.
The shared target keeps those libraries PRIVATE.

## 3. Shared architecture

`libqtrust_qtcore.so` is a **single** DSO containing:

- the five C++ compatibility translation units (QByteArray, QString, QObject,
  QMetaType, QVariant);
- the complete Rust `qt-core` staticlib, embedded with whole-archive
  semantics so FFI entry points referenced only from inline C++ headers are
  present;
- the Rust standard library and compiler-builtins from that staticlib.

Verified ELF properties on Linux (Release build):

- ELF type `DYN`; `SONAME` = `libqtrust_qtcore.so.1`;
- `VERSION`/`SOVERSION` = `1.0.0` / `1`;
- `RUNPATH` = `$ORIGIN` (relocatable, also used for the installed library via
  `BUILD_WITH_INSTALL_RPATH`);
- public C ABI (`qba_*`, `qstr_*`, `qmt_*`, `qobject_*`, ...) and public C++
  wrapper symbols exported under version node `QTRUST_QT_CORE_1.0`
  (`cmake/QTRustCore.map`); all other symbols local;
- no `NEEDED` entry for `libQt6Core`, `libQt5Core`, or `libqt_core.so`;
- no undefined internal Rust symbols (`ldd -r` clean).

`ctest -R 'dynamic_library_elf_check|link_dependency_check'` verifies these
properties automatically.

## 4. Static architecture

A plain CMake `STATIC` target archives **only** its listed C++ objects; adding
`libqt_core.a` with `target_link_libraries()` would not put its members into
`libqtrust_qtcore.a`. The static distribution therefore does this:

1. `qtrust_qtcore_static` compiles the same five C++ sources with
   `POSITION_INDEPENDENT_CODE=ON` and `QTRUST_QT_CORE_STATIC` defined (so
   `QTRUST_EXPORT` is empty and Windows consumers do not see `dllimport`).
2. A `POST_BUILD` step invokes `cmake/QTRustMergeStatic.cmake`, which runs the
   archiver's MRI script
   (`OPEN libqtrust_qtcore.a` / `ADDLIB libqt_core.a` / `SAVE` / `END`).
   On MSVC the equivalent is `lib.exe /OUT:...` with both libraries.
3. The resulting single `libqtrust_qtcore.a` is installed and exported as
   `QTRust::CoreStatic`. Consumers never see `libqt_core.a`, Cargo paths, or
   object names.
4. `Threads::Threads` and `${CMAKE_DL_LIBS}` are propagated through the
   imported target, and `QTRustCoreConfig.cmake` calls `find_dependency(Threads)`.

The Rust staticlib is compiled once with
`RUSTFLAGS=-C relocation-model=pic --remap-path-prefix=...` and is shared by
both distributions. Because the merged archive contains exactly one copy of
the Rust `REGISTRY`/`OnceLock` globals, the QMetaType registry is unique within
each executable. `runtime_state_test_static` (two translation units) verifies
this; `static_link_dependency_check` verifies that no Rust FFI symbol remains
undefined and that no shared QtCore is pulled in.

## 5. Installation layout

With prefix `/opt/qtrust` (paths follow `GNUInstallDirs`):

```text
/opt/qtrust/include/QtCore/...                 # public C++ and FFI headers
/opt/qtrust/include/qt-ffi/...                 # FFI status header
/opt/qtrust/lib64/libqtrust_qtcore.so.1.0.0    # shared (when enabled)
/opt/qtrust/lib64/libqtrust_qtcore.so.1
/opt/qtrust/lib64/libqtrust_qtcore.so
/opt/qtrust/lib64/libqtrust_qtcore.a           # merged static (when enabled)
/opt/qtrust/lib64/cmake/QTRustCore/            # Config, Version, Targets
```

No test sources, example sources, Cargo archives, or build directories are
installed.

## 6. Consumer usage

```cmake
find_package(QTRustCore CONFIG REQUIRED)

# exactly one of these per executable:
target_link_libraries(my_app PRIVATE QTRust::CoreShared)
# target_link_libraries(my_app PRIVATE QTRust::CoreStatic)
```

Set `CMAKE_PREFIX_PATH` (or `QTRustCore_DIR`) to the install prefix. The
installed consumers built by `installed_consumer_check` and
`installed_static_consumer_check` use only these public artifacts, compile
against `$prefix/include`, and run without `LD_LIBRARY_PATH` or access to the
development build directory.

## 7. Platform status

| Platform | Status |
|---|---|
| Linux / ELF / GCC 16 | Fully built and verified (Debug, Release, both formats, both installed consumers, differential test) |
| Windows / MSVC | Prepared (`/WHOLEARCHIVE`, `lib.exe` merge, `__declspec` handling via `QTRUST_QT_CORE_STATIC`) but **not built or tested** |
| macOS / Apple Clang | Prepared (`@rpath` install name, `-force_load` for shared, `ar -M` merge) but **not built or tested** |

RPATH/RUNPATH, import libraries and dylib install names on those platforms
still need real validation before any support claim is made.

## 8. Known functional defects found while verifying this distribution

These are implementation defects, not build-system defects. They are left
unchanged here (out of scope) and reported with reproductions:

1. `QString::toUtf8()` on a handle-backed string returns a `Box<Vec<u8>>`
   from FFI that the C++ wrapper reinterprets as `QByteArray`. Construction
   from `QByteArray` and `toUtf8()` on a null string work. Reproduce with the
   `qstring_test` SKIP case or the reference application's QString section.
2. `QByteArray::append_slice()` reserves capacity without resizing the
   vector, so a later `append(char)` indexes past `data.len()` and panics.
   Reproduce:
   ```cpp
   QByteArray b("a");
   b.append("bc");   // append_slice
   b.append('d');    // append_byte -> panic in qbytearray.rs
   ```
   The reference application avoids this ordering and documents it as a SKIP.
3. `QByteArray::clear()` leaves the array non-null; only size/emptiness are
   guaranteed by the reference checks.
4. Appending to a default-constructed `QByteArray`/`QString` is a no-op
   because the C++ wrapper ignores a null handle.
5. Named time zones (`Qt::TimeZone`) and the wider QObject meta-object,
   signals/slots, properties and event APIs are not implemented.

None of these are hidden by converting failing checks to SKIPs: each is an
explicitly explained pre-existing limitation also documented in
`rust-qt/docs/API_COVERAGE.md` and `CORE_TESTING.md`.
