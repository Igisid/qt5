# Foundation Architecture — Qt Rust Reimplementation

> **Historical note:** This document describes the original static-library
> workspace layout. The current consumer artifact is the shared library
> `libqtrust_qtcore.so.1.0.0` embedding the Rust static archive privately, with
> CMake package target `QTRust::Core`. See
> [`DYNAMIC_LIBRARY_ARCHITECTURE.md`](../../DYNAMIC_LIBRARY_ARCHITECTURE.md),
> [`DYNAMIC_LIBRARY_BUILDING.md`](../../DYNAMIC_LIBRARY_BUILDING.md), and
> [`DYNAMIC_LIBRARY_SYMBOLS.md`](../../DYNAMIC_LIBRARY_SYMBOLS.md).

## 1. Workspace Structure

```
rust-qt/
├── Cargo.toml                          # Workspace root (qt-ffi + qt-core)
├── Cargo.lock                          # Lockfile
├── rust-toolchain.toml                  # nightly-2026-11-26
├── CMakeLists.txt                       # Top-level CMake: build Rust + link C++
│
├── crates/
│   ├── qt-ffi/                          # C ABI boundary types
│   │   ├── Cargo.toml                   # qt-ffi staticlib
│   │   └── src/
│   │       └── lib.rs                   # QByteArrayHandle, FfiStatus
│   │
│   └── qt-core/                         # Qt Core value types (Rust impl)
│       ├── Cargo.toml                   # qt_core staticlib, depends qt-ffi
│       └── src/
│           ├── lib.rs                   # Re-exports
│           ├── qbytearray.rs            # QByteArray Rust implementation
│           └── qbytearray_ffi.rs        # C ABI exports (qba_* functions)
│
├── cpp/
│   └── qtcore/
│       ├── include/
│       │   └── QtCore/
│       │       └── QByteArray.h         # C++ compatibility header
│       └── src/
│           └── qbytearray_compat.cpp    # Compat shim (empty for now)
│
├── tests/
│   └── cpp/
│       └── qbytearray_test.cpp          # C++ integration test (20 tests)
│
└── docs/
    ├── FOUNDATION_ARCHITECTURE.md       # This file
    ├── FFI_CONTRACT.md
    ├── QBYTEARRAY_IMPLEMENTATION.md
    ├── BUILDING.md
    └── API_COVERAGE.md
```

## 2. Crate Dependencies

```
qt-core ──depends on──> qt-ffi
    ↑                        (no deps)
    │
 C++ wrapper links against qt_core staticlib
```

**Direction of dependency:**

```
C++ layer ──links──> qt_core (staticlib) ──depends──> qt-ffi (staticlib)
```

No cycles. qt-ffi is the foundation. qt-core builds on top.

## 3. Build System

### CMake Integration

CMake builds the Rust static library via `cargo build`, then links the C++
compatibility library against it. The Rust build is triggered as a CMake custom
command before compiling C++ sources.

**Key files:**
- `rust-qt/CMakeLists.txt` — top-level CMake: cargo build, link staticlib, compile tests
- `rust-qt/crates/qt-core/Cargo.toml` — Rust workspace member

**Build process:**
1. CMake runs `cargo build --release` in rust-qt/
2. Result: `target/release/libqt_core.a`
3. CMake copies it to `build/lib/libqt_core.a`
4. C++ `qtrust_qtcore` staticlib is compiled, linked against `libqt_core.a`
5. C++ `qbytearray_test` executable is compiled, linked against `qtrust_qtcore`

### Cargo Dependencies

```toml
# crates/qt-core/Cargo.toml
[dependencies]
qt-ffi = { path = "../qt-ffi" }

# crates/qt-ffi/Cargo.toml
[dependencies]
# (none — pure Rust types for FFI)
```

No external dependencies. No network access needed after setup.

## 4. Design Principles

1. **Rust implementation, C++ compatibility layer** — all logic in Rust, C++ is
   thin wrappers
2. **C ABI boundary** — only C-compatible types cross the Rust/C++ boundary
3. **Opaque handles** — Rust-owned data accessed via `void*` handles
4. **Copy-on-write** — Qt semantics preserved via `Arc::strong_count()` checks
5. **No CXX or autocxx** — hand-written C FFI for maximum control
6. **Panic safety** — all FFI functions wrapped in `catch_unwind`
7. **Trailing NUL** — internal data always includes trailing NUL for `constData()`

## 5. Future Expansion

This workspace structure supports adding more crates:
- `qt-core` → add `qstring/`, `qvariant/` modules
- New crates: `qt-meta/` (meta-type registry), `qt-object/` (QObject)
- C++ headers grow alongside Rust crates

The CMakeLists.txt can be extended with additional C++ wrapper libraries
(qtrust_qtgui, qtrust_qwidgets, etc.) linking to their respective Rust crates.
