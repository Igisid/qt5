# Dynamic Library Architecture

This document describes the shared-library architecture for the Rust Qt Core
foundation subset. It records the problem found in the earlier dynamic-linking
work, the selected single-library design, the rejected two-library alternative,
and the Linux implementation and validation scope.

Related documents:

- [`DYNAMIC_LIBRARY_BUILDING.md`](DYNAMIC_LIBRARY_BUILDING.md) — build,
  install, package export, sanitizer, and platform notes.
- [`DYNAMIC_LIBRARY_SYMBOLS.md`](DYNAMIC_LIBRARY_SYMBOLS.md) — export policy,
  version script, linker-map analysis, ELF and symbol verification.
- [`CORE_TESTING.md`](CORE_TESTING.md) — reproducible Cargo/CMake/CTest,
  sanitizer, Valgrind, differential, and link verification workflow.

## Provenance

- Task baseline: `5023987576001f704097912c0d393fab10e40ab7`
  (`test(qt-core): add reproducible CMake/CTest infrastructure`).
- Worktree: `/tmp/opencode/dynamic-work`, branch
  `integrate/dynamic-lib-architecture`.
- The latest `dev` at validation time was
  `9c629b405b6463f87e397591acdc76f18625cea3`; it only added repository workflow
  documentation after the task baseline. Integration into `dev` is tracked
  separately in the task report.

## Problem found in the earlier dynamic attempt

The salvaged work had attempted to make the C++ compatibility layer dynamic,
but the generated link lines selected a shared `libqt_core.so` via `-lqt_core`
while still expecting the Rust static library to be embedded. The resulting
failure had several root causes:

1. A whole-archive option applied to a shared library does not extract and
   embed archive members. The Rust implementation objects were not present in
   the compatibility DSO, leaving unresolved Rust FFI calls.
2. The compatibility library was built with hidden symbol visibility, but the
   public C++ wrappers and C ABI entry points referenced by inline headers and
   templates were not annotated for export.
3. Rust `no_mangle` FFI entry points were not covered by a complete export
   policy, so even when present they were not reliably visible to consumers or
   were mixed with internal Rust symbols.

The fix is not an extra linker flag added to the old layout. It is an explicit
boundary: one consumer-facing DSO that privately embeds the complete Rust
static archive, exports the intended public C++/FFI surface, and hides
everything else.

## Selected architecture: one consumer shared library (Option A)

```
consumer executable / library
        |
        |  NEEDED libqtrust_qtcore.so.1
        |  dynamic references to public C++ wrappers and FFI entry points
        v
libqtrust_qtcore.so.1.0.0  (SONAME: libqtrust_qtcore.so.1)
  ├── C++ compatibility wrapper objects (PIC, hidden by default)
  │     qbytearray_compat.cpp, qstring_compat.cpp, qobject_compat.cpp,
  │     qmetatype_compat.cpp, qvariant_compat.cpp
  ├── exported public C++ wrappers and C ABI (QTRUST_EXPORT + ELF version script)
  ├── embedded Rust qt-core runtime from libqt_core.a (whole-archive, private)
  │     single process-wide QMetaType/QVariant/QObject registry and allocations
  └── private system dependencies: libstdc++, libgcc_s, libc, loader, threads/dl
```

Key properties:

- `libqtrust_qtcore.so.1.0.0` is an ELF `DYN` shared object with
  `SONAME libqtrust_qtcore.so.1` and the usual version/symlink chain.
- The complete `${RUST_CORE_LIB}` (`libqt_core.a`) is linked privately with
  whole-archive semantics. Every Rust object whose FFI symbols may be called
  from C++ wrapper objects or downstream inline wrappers is present.
- Consumers link only `libqtrust_qtcore.so` (or the imported CMake target
  `QTRust::Core`). They never link `libqt_core.a` or `libqt_core.so`.
- Only one copy of the Rust runtime exists in each process. Therefore the
  `QMetaType` registry, custom type IDs, `QVariant` operations, and Rust heap
  allocations are shared across all translation units and all libraries loaded
  into that process. Separate executables start with a fresh registry (for
  example the test consumer observes custom type id `65536` in each process).
- The C++ compatibility layer and Rust runtime remain separate source
  languages/build steps, but ship as one versioned ABI artifact. There is no
  second public DSO to coordinate.

### Runtime state verification

`runtime_state_test` links two translation units (`runtime_state_test.cpp` and
`runtime_state_peer.cpp`) against the DSO. It verifies that:

- both TUs register and observe the same custom type ID;
- duplicate registration increments the shared registry once;
- `QMetaType::fromType`, name lookup, `QVariant` roundtrip/equality, and
  `QString` operations agree across TUs;
- repeated `QVariant`/`QString` creation/destruction (500 iterations) leaves the
  custom registry count stable.

The installed consumer test repeats this across two separately built
executables, repeated runs, and multiple translation units using only the
installed package. Both report custom type ID `65536` and no registry drift.

## Rejected alternative: two public shared libraries (Option B)

Option B would build both `libqt_core.so` (Rust runtime/FFI) and
`libqtrust_qtcore.so` (C++ wrappers), with the wrapper library depending on the
Rust DSO.

Advantages considered:

- clearer language boundary and independent versioning of the Rust runtime;
- smaller wrapper DSO;
- Rust runtime could potentially be reused directly by FFI-only consumers.

Why it was rejected:

- Inline C++ headers/templates call FFI functions directly and are compiled
  into consumer translation units. Those consumers would need to link both
  public DSOs explicitly or receive a propagated `INTERFACE_LINK_LIBRARIES`
  entry for the second DSO. The current packaging requirement is a single
  `QTRust::Core` link dependency.
- It doubles the public ABI/version/SONAME surface and requires coordinating
  loader search paths (`$ORIGIN`/`@rpath`), symbol versions, and package
  metadata for two libraries.
- The Rust static archive already has no independent public consumer contract
  in this project; keeping it as a build-time implementation detail avoids
  exposing unstable Rust/FFI internals as a second supported library.
- Whole-archive embedding of a staticlib into one DSO is straightforward and
  has already been proven with GNU BFD, mold/Wild, and CMake 3.16 fallback
  link lines, whereas a two-DSO chain would add runtime lookup failure modes
  for no functional gain in this repository.

The two-library layout remains a possible future refactoring if a supported
FFI-only consumer or independent Rust runtime lifecycle is required, but it is
not the architecture delivered here.

## Visibility and ABI policy

The public boundary is defined in two layers:

1. `QTRUST_EXPORT` in `QtCore/QTRUST_EXPORT.h` annotates public C++ classes
   and C ABI declarations. Under GCC/Clang it expands to
   `__attribute__((visibility("default")))`; under Windows it expands to
   `__declspec(dllexport)` while building the library and `dllimport` for
   consumers; `QTRUST_QT_CORE_STATIC` is available as an escape hatch.
2. The Linux linker version script `rust-qt/cmake/QTRustCore.map` exports only
   the FFI prefixes (`qba_*`, `qstr_*`, `qdate_*`, `qtime_*`, `qdatetime_*`,
   `qvar_*`, `qmt_*`, `qobject_*`) and the public C++ wrapper symbols for
   `QMetaType`, `QVariant`, `QObject`, and `QObjectData`; `local: *;` hides
   everything else.

The library target uses `CXX_VISIBILITY_PRESET hidden`,
`VISIBILITY_INLINES_HIDDEN ON`, and `-fPIC`/PIC Rust objects. `QObject` is
registered directly from its C++ constructor through the exported
`qobject_register` C ABI entry point; no internal allocation hook is needed or
exported. Exact counts, symbol dependency tables, and ELF verification are in
[`DYNAMIC_LIBRARY_SYMBOLS.md`](DYNAMIC_LIBRARY_SYMBOLS.md).

## Relocatability and packaging

- The library is always built with install compatible `RUNPATH` (`$ORIGIN` on
  Linux, `@loader_path`/`@rpath` on Apple platforms) using
  `BUILD_WITH_INSTALL_RPATH ON`; the build-tree and installed library do not
  carry the absolute source/build directory.
- Rust toolchain and Cargo registry paths embedded in runtime strings are
  remapped (`/rustup`, `/cargo`) so release binaries do not contain the build
  machine's home directory.
- `cmake --install` installs the shared library and headers only, plus the
  `QTRustCore` CMake package. It does not install a static archive or test
  sources.
- The installed package exports `QTRust::Core` with public include directories
  and C++20 requirement, and does not leak the Rust archive path or private
  link dependencies.

## Platform portability status

### Linux (implemented and verified)

Implemented with ELF shared library, SONAME/SOVERSION, GNU version script,
`--no-undefined`/`-z defs`/`--as-needed`, whole-archive embedding, relocatable
`$ORIGIN` RUNPATH, installed consumer test, and scripted ELF/linker-map checks.
Validated on Linux x86_64 with GCC 16/Clang 23, GNU BFD and Wild/mold, and
CMake 4.2 and 3.16.8.

### Windows DLL/import library (portable logic, not built/tested)

The CMake contains the corresponding portable branches:

- `QTRUST_EXPORT` maps to `__declspec(dllexport)` while building
  `QTRUST_QT_CORE_BUILDING_LIBRARY`, and `__declspec(dllimport)` for consumers.
- Shared target uses `RUNTIME`/`LIBRARY`/`ARCHIVE` destinations so the DLL,
  import library, and package layout follow `GNUInstallDirs`.
- Whole-archive fallback uses MSVC `/WHOLEARCHIVE:<archive>`; CMake 3.24+
  uses `$<LINK_LIBRARY:WHOLE_ARCHIVE,...>` when supported.
- No Windows build has been executed in this environment. MSVC symbol
  export/import behavior, runtime DLL placement, and the exact `/WHOLEARCHIVE`
  behavior remain to be validated on Windows before claiming support.

### macOS dylib/@rpath (portable logic, not built/tested)

The CMake configures `INSTALL_NAME_DIR "@rpath"`, library install RPATH
`@loader_path`, test build RPATH `@loader_path/lib`, and uses
`-Wl,-force_load,<archive>` for whole-archive embedding when not using the
CMake 3.24+ generator expression. The ELF version script is intentionally
Linux-only. On macOS a linker exported-symbol list would be needed to enforce
the same complete hiding policy for Rust symbols; this has not been implemented
or tested. No macOS dylib build has been executed in this environment.

## Functional scope and preserved limitations

This work changes the distribution/link architecture and symbol visibility; it
does not add new Qt classes. The integrated QObject lifecycle work makes the
C++ QObject wrapper register with the Rust registry, so parent-child
destruction cascade, reparenting, and cycle rejection now pass
`qobject_test`. Remaining behavioral limitations are documented in
`CORE_TEST_EXECUTION_REPORT.md` and `CORE_TESTING.md`:

- QObject support is lifecycle-only (no `QMetaObject`/`Q_OBJECT`, signals/slots,
  properties, events/timers, `deleteLater`, thread affinity, or
  `findChild`/`findChildren`).
- QString `toUtf8()` handle-backed FFI mismatch, null/empty conflation, and
  default-constructed append no-op remain explicit `qstring_test` skips.
- QByteArray `clear()` nullness remains a known difference from Qt 6.12.1 in
  the differential probe.
- Named time zones/DST, full Qt API surface, Windows/macOS builds, and the
  original Qt test suite remain out of scope.
