# Dynamic Library Symbols, ELF, and Linker Map Analysis

This document records the export policy, symbol dependency mapping, linker map
analysis, ELF verification, and platform symbol-portability notes for
`libqtrust_qtcore`. Architecture and build details are in
[`DYNAMIC_LIBRARY_ARCHITECTURE.md`](DYNAMIC_LIBRARY_ARCHITECTURE.md) and
[`DYNAMIC_LIBRARY_BUILDING.md`](DYNAMIC_LIBRARY_BUILDING.md).

## Export policy

### Header annotations: `QTRUST_EXPORT`

`rust-qt/cpp/qtcore/include/QtCore/QTRUST_EXPORT.h` defines:

- `QTRUST_QT_CORE_STATIC`: empty (static/embedded use);
- Windows/Cygwin: `__declspec(dllexport)` when
  `QTRUST_QT_CORE_BUILDING_LIBRARY` is defined for the library build, otherwise
  `__declspec(dllimport)`;
- GCC/Clang: `__attribute__((visibility("default")))`;
- other compilers: empty fallback.

All public C++ classes and out-of-line declarations are annotated:
`QByteArray`, `QString`, `QDate`, `QTime`, `QDateTime`, `QVariant`,
`QMetaType`, `QObject`/`QObjectData`, and the corresponding C ABI declarations
used by the headers. `qt-ffi/QFfiStatus.h`, inline template helpers
(`QMetaTypeId.h`, `qmt_type_ops.h`), and `qmt_registry.h` need no per-symbol
attribute because they call exported FFI entry points and inline templates are
emitted into consumer objects. The shared target is compiled with
`CXX_VISIBILITY_PRESET hidden` and `VISIBILITY_INLINES_HIDDEN ON`; `-fPIC` and
Rust PIC relocation model are used for all objects embedded into the DSO.

### Linux version script

`rust-qt/cmake/QTRustCore.map` exports under version node
`QTRUST_QT_CORE_1.0`:

- C ABI prefixes: `qba_*`, `qstr_*`, `qdate_*`, `qtime_*`, `qdatetime_*`,
  `qvar_*`, `qmt_*`, `qobject_*`;
- public out-of-line C++ symbols (mangled patterns): `_ZN7QObject*`,
  `_ZNK7QObject*`, `_ZTV7QObject`, `_ZTI7QObject`, `_ZTS7QObject`,
  `_ZN11QObjectData*`, `_ZNK11QObjectData*`, `_ZTV11QObjectData`,
  `_ZTI11QObjectData`, `_ZTS11QObjectData`, `_ZN9QMetaType*`,
  `_ZNK9QMetaType*`, `_ZN8QVariant*`, `_ZNK8QVariant*`.

Everything else matches `local: *;`, including internal Rust symbols
(`_R*`, `rust_eh_personality`), compiler-generated runtime helpers, and C++
template instantiations emitted by wrapper objects. Mangled patterns are used
deliberately: demangled wildcard patterns are linker-specific and were not
reliable across GNU BFD and Wild during verification.

### `QObject` lifecycle registration

`qobject_compat.cpp` registers each `QObject` directly with the Rust registry
from its constructor via the exported `qobject_register` C ABI entry point.
Destruction calls the exported `qobject_begin_destroy`,
`qobject_take_next_child`, and `qobject_unregister_child` entries; runtime
parent operations use `qobject_set_parent`/`qobject_get_parent`, and queries
use `qobject_is_valid`/`qobject_child_count`. No internal C++/Rust allocation
callback symbol exists or is exported.

## Symbol dependency table

| Origin / consumer reference | Symbols referenced | Resolution in final DSO / executable | Visibility |
|---|---|---|---|
| C++ wrapper objects in `libqtrust_qtcore` (`*_compat.cpp`) | `qba_*`, `qstr_*`, `qdate_*`, `qtime_*`, `qdatetime_*`, `qvar_*`, `qmt_*`, `qobject_*` FFI | Resolved at DSO link time from `libqt_core.a` embedded by whole-archive | FFI symbols exported with `QTRUST_QT_CORE_1.0`; other Rust/core internals local |
| `qobject_compat.cpp` constructor/destructor path | Exported `qobject_*` FFI entries | Resolved at DSO link time from embedded `libqt_core.a` | Exported with `QTRUST_QT_CORE_1.0` |
| Inline headers/templates compiled in consumer TUs (`QMetaType`, `QVariant`, `QString`, etc.) | Public FFI prefixes (`qmt_*`, `qvar_*`, `qstr_*`, ...) | Dynamic undefined references in executable/libraries, resolved from `libqtrust_qtcore.so.1` | Exported by DSO with version node |
| Consumer usage of out-of-line wrappers (`QObject` in `qobject_test`, `QMetaType`, `QVariant`) | Mangled public C++ symbols (`_ZN7QObject*`, `_ZNK9QMetaType*`, `_ZN8QVariant*`, ...) | Dynamic undefined references resolved from `libqtrust_qtcore.so.1` | Exported by DSO; templates/inlines in consumer |
| Embedded Rust runtime (`libqt_core.a`) | Rust `std`/`core` and libc/libm/libgcc helper calls | Resolved internally or against `libstdc++.so.6`, `libgcc_s.so.1`, `libc.so.6`, loader | Internal Rust symbols localized; only public FFI and C++ wrappers exported |
| Test executables created by CMake | Either FFI entry points or public C++ wrappers (for `qobject_test`) | `NEEDED libqtrust_qtcore.so.1`; no local FFI definitions | Public ABI only |
| Installed consumer executables | FFI and public C++ wrappers via `QTRust::Core` | `NEEDED libqtrust_qtcore.so.1`; resolved from staged install | Public ABI only |

### FFI exported symbol inventory

From the final Release library (`nm -D --defined-only`, stripping `@version`):

| Prefix | Count | Example |
|---|---:|---|
| `qba_` | 17 | `qba_new`, `qba_clone`, `qba_append`, `qba_equal` |
| `qstr_` | 28 | `qstr_new`, `qstr_new_from_utf8`, `qstr_clone`, `qstr_size`, `qstr_to_utf8` |
| `qdate_` | 23 | `qdate_new`, `qdate_new_ymd`, `qdate_clone` |
| `qtime_` | 20 | `qtime_new`, `qtime_new_hms`, `qtime_clone` |
| `qdatetime_` | 31 | `qdatetime_new`, `qdatetime_clone`, `qdatetime_to_msecs_since_epoch` |
| `qvar_` | 17 | `qvar_new`, `qvar_from_type`, `qvar_clone`, `qvar_destroy`, `qvar_equals` |
| `qmt_` | 25 | `qmt_init_registry`, `qmt_register_type`, `qmt_descriptor`, `qmt_type_name` |
| `qobject_` | 8 | `qobject_register`, `qobject_begin_destroy`, `qobject_take_next_child`, `qobject_set_parent` |
| **FFI total** | **169** | |
| Public C++ wrappers | 61 | `QMetaType`, `QVariant`, `QObject`, `QObjectData` out-of-line symbols and RTTI/vtables |
| **Total exported dynamic symbols** | **230** | plus version node `QTRUST_QT_CORE_1.0` (BFD `nm -D` reports 231 including the version node; filter by symbol type/version) |

No Rust runtime symbols, `_ZN...QtPrivate` symbols, legacy `qobject_new` or
`qobject_cpp_new` symbols, or private C++ template symbols appear in the
exported set.

## Linker map analysis

A GNU BFD build (`-DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=bfd`) generated
`qtrust_qtcore.map` (833,394 bytes in `/tmp/opencode/final-bfd`):

| Check | Result |
|---|---|
| Map entries referencing `libqt_core.a(` | **2479** |
| Map references to `libqt_core.so` | **0** |
| Whole archive member extraction | Rust object members listed under `libqt_core.a(...)` in map, including `qt_core-*.rcgu.o` |
| `qmt_register_type`, `qstr_new`, `qba_new`, `qvar_new`, `qobject_register` | Present in map from `libqt_core.a(...)` members; no `qobject_new`/`qobject_cpp_new` entry |
| `QObject` public wrappers | Present in map from `qobject_compat.cpp.o`, exported via version script |

The linker-map probe in CMake emits the map only when the active linker
supports `-Map`; Wild/mold configurations build without a map and the ELF
verifier reports `NOTE: linker map not present` instead of failing. The
`dynamic_library_elf_check` verifier checks the map when supplied:
`libqt_core.a` must appear and `libqt_core.so` must not.

## ELF verification results (Linux x86_64, Release)

Inspected with `readelf -h`, `readelf -d`, `readelf -Ws`, `readelf -V`,
`nm -D`, `objdump -T`, `ldd -r`, and the scripted checks
`rust-qt/tests/verify_dynamic_library.sh` and
`rust-qt/tests/verify_link_dependencies.sh`.

### Shared object

| Property | Observed |
|---|---|
| ELF class/type | `ELF64`, `DYN (Shared object file)`, x86-64 |
| SONAME | `libqtrust_qtcore.so.1` |
| Symlinks | `libqtrust_qtcore.so -> libqtrust_qtcore.so.1 -> libqtrust_qtcore.so.1.0.0` |
| RUNPATH/RPATH | `RUNPATH [$ORIGIN]`; no RPATH, no build/source path |
| NEEDED | `libstdc++.so.6`, `libgcc_s.so.1`, `libc.so.6`, `ld-linux-x86-64.so.2` |
| QtCore / Rust shared dependency | None; no `libQt*Core`, no `libqt_core.so` |
| TEXTREL | None |
| Dynamic defined symbols | 230 (169 public FFI + 61 public C++), version node `QTRUST_QT_CORE_1.0` |
| Undefined dynamic symbols | 52 imports, all satisfied by NEEDED runtime libraries; no `_R*`, `qobject_new`/`qobject_cpp_new`, or internal Rust references |
| `ldd -r` | No `undefined symbol`, no `not found` |
| Version information | `.gnu.version_d` defines `QTRUST_QT_CORE_1.0`; `.gnu.version_r` requires CXXABI/GLIBC/GCC versions |
| Development paths in binary strings | None after path remapping (`/home/...`, `/tmp/...`, worktree/build paths absent; Rust source paths use `/rustup/...` and `/cargo/...`) |
| `objdump -T` / `readelf -Ws` | Show public `qmt_register_type` and public C++ symbols in dynamic table; internal symbols remain local |

The 52 dynamic imports are all standard runtime imports:

- glibc/libc: allocation (`malloc`, `calloc`, `realloc`, `free`, `posix_memalign`),
  memory/string (`memcpy`, `memmove`, `memset`, `bcmp`, `strlen`), file/process
  (`read`, `write`, `writev`, `open64`, `close`, `fstat64`, `stat64`, `statx`,
  `readlink`, `getcwd`, `realpath`, `getenv`, `getrandom`, `gettid`, `syscall`),
  time (`localtime_r`, `mktime`), thread/TLS helpers (`pthread_key_*`,
  `__tls_get_addr`), error/locale (`__errno_location`, `__xpg_strerror_r`),
  `dl_iterate_phdr`, `abort`, and `__cxa_finalize`;
- libstdc++/C++ ABI: `__cxa_guard_*`, `__cxa_call_terminate`,
  `_Znwm`, `_ZdlPvm`, `_ZTVN10__cxxabiv117__class_type_infoE`,
  `__gxx_personality_v0`;
- libgcc unwind: `_Unwind_Backtrace`, `_Unwind_GetIP`, `_Unwind_Resume`;
- weak loader hooks: `__gmon_start__`, `_ITM_deregisterTMCloneTable`,
  `_ITM_registerTMCloneTable`.

### Test and consumer executables

| Binary | NEEDED | RUNPATH/RPATH | Dynamic references |
|---|---|---|---|
| `qbytearray_test` | `libqtrust_qtcore.so.1`, `libstdc++.so.6`, `libm.so.6`, `libgcc_s.so.1`, `libc.so.6` | `$ORIGIN/lib` | `qba_*` |
| `qstring_test` | same pattern | `$ORIGIN/lib` | `qstr_*`, `QMetaType`/`QVariant` public wrappers |
| `qdatetime_test` | same pattern | `$ORIGIN/lib` | `qdate_*`, `qtime_*`, `qdatetime_*` |
| `qmetatype_test` | same pattern | `$ORIGIN/lib` | `QMetaType` public wrappers / `qmt_*` |
| `qvariant_test` | same pattern | `$ORIGIN/lib` | `QVariant` public wrappers / `qvar_*` |
| `core_integration_test` | same pattern | `$ORIGIN/lib` | mixed public FFI/C++ |
| `runtime_state_test` | same pattern | `$ORIGIN/lib` | mixed public FFI/C++ |
| `qobject_test` | same pattern | `$ORIGIN/lib` | public `QObject`/`QObjectData` C++ symbols (not FFI) |
| installed `consumer_one` / `consumer_two` | `libqtrust_qtcore.so.1`, `libstdc++.so.6`, `libm.so.6`, `libgcc_s.so.1`, `libc.so.6` | CMake build-tree RUNPATH to staged prefix libdir | public FFI/C++ |
| `core_value_diff_rust` | `libqtrust_qtcore.so.1` + runtime libs | `$ORIGIN/lib` | public FFI/C++ |
| `core_value_diff_reference` | `libQt6Core.so.6` + runtime libs (intentional reference Qt) | n/a | Qt 6 reference |

No normal executable contains local definitions of Rust FFI symbols; they
resolve them through the shared library. `verify_link_dependencies.sh` checks
all normal test executables and fails on system QtCore dependency, missing
`NEEDED`, local FFI definitions, or non-`$ORIGIN` RPATH.

## Reproducing verification

```bash
# Configure/build and run all CTest checks (includes ELF and installed consumer)
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release
cmake --build build/rust-qt --parallel
ctest --test-dir build/rust-qt --output-on-failure

# Standalone ELF/symbol verifier
bash rust-qt/tests/verify_dynamic_library.sh \
  build/rust-qt/lib/libqtrust_qtcore.so.1.0.0 \
  build/rust-qt/qtrust_qtcore.map   # omit map if active linker lacks -Map

# Inspect exports/imports/dependencies directly
readelf -h build/rust-qt/lib/libqtrust_qtcore.so.1.0.0
readelf -d build/rust-qt/lib/libqtrust_qtcore.so.1.0.0
readelf -V  build/rust-qt/lib/libqtrust_qtcore.so.1.0.0
nm -D --defined-only build/rust-qt/lib/libqtrust_qtcore.so.1.0.0 | c++filt
nm -D --undefined-only build/rust-qt/lib/libqtrust_qtcore.so.1.0.0
objdump -T build/rust-qt/lib/libqtrust_qtcore.so.1.0.0 | grep qmt_register_type
ldd -r build/rust-qt/lib/libqtrust_qtcore.so.1.0.0

# Generate a GNU BFD map explicitly
cmake -S rust-qt -B build/rust-qt-bfd \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=bfd \
  -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=bfd
cmake --build build/rust-qt-bfd --parallel
grep -c 'libqt_core\.a(' build/rust-qt-bfd/qtrust_qtcore.map
grep -c 'libqt_core\.so' build/rust-qt-bfd/qtrust_qtcore.map
```

## Cross-platform symbol notes

- **Linux ELF (verified):** `QTRUST_EXPORT` plus version script, `--no-undefined`
  and `-z,defs`; `nm -D`/`readelf` verification as above.
- **Windows DLL/import library (not built/tested):** `__declspec(dllexport)` /
  `dllimport` driven by `QTRUST_QT_CORE_BUILDING_LIBRARY`; CMake routes DLL to
  `bin` and import library/archive to `lib`. A `.def` file or MSVC
  `__declspec` export list should be validated on a real Windows toolchain to
  confirm no internal Rust symbols are exported. `/WHOLEARCHIVE` is the
  intended private embedding mechanism; this remains untested here.
- **macOS dylib/@rpath (not built/tested):** install name `@rpath`, library
  RPATH `@loader_path`, test RPATH `@loader_path/lib`, whole-archive via
  `-force_load`. Because ELF version scripts do not apply on Mach-O, an
  exported-symbols list (or equivalent visibility audit of the Rust static
  archive) is still needed for strict hiding on macOS; no claim of tested
  macOS behavior is made.
