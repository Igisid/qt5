# Crate Selection — Recommended Rust Crates and Custom Implementations

## 1. Evaluation Criteria

Each crate is evaluated against these criteria:
- **Feature compatibility** — does it support required Qt semantics?
- **Platform support** — does it work on all Qt target platforms?
- **Maintenance** — is the crate actively maintained?
- **License** — is the license compatible with Qt licensing?
- **MSRV** — what minimum Rust version is required?
- **Performance** — is it competitive with Qt's C++ implementation?
- **Integration complexity** — how much work to adapt?
- **Dependencies** — how many transitive dependencies does it add?

## 2. String Handling

### QString

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| **Custom implementation** | — | N/A | Very High | MPL-2.0 |
| `unic_ucstr` | `unic-ucstr` | Partial | High | MIT/Apache-2.0 |
| `rust_strint` | — | No | — | — |

**Recommendation: Custom implementation**

QString uses UTF-16 encoding with implicit sharing (CoW). No existing Rust crate supports:
- UTF-16LE encoding with surrogate pairs
- Implicit sharing (copy-on-write reference counting)
- Qt's string comparison semantics
- QStringView zero-copy view pattern
- QStringBuilder expression templates

**Key requirements:**
- `QStringData` with ref counting (like `QArrayDataPointer`)
- UTF-16 storage with surrogate pair support
- `QStringView` as zero-copy view
- `QStringBuilder` for efficient concatenation

**Alternative:** Use `std::string` (UTF-8) internally and convert to UTF-16 only at FFI boundary. This trades some efficiency for simpler implementation.

### QByteArray

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| **Custom implementation** | — | N/A | Medium | MPL-2.0 |
| `Vec<u8>` | std | Yes (trivially) | Low | MIT |

**Recommendation: Use `Vec<u8>` with wrapper**

QByteArray is essentially a `Vec<u8>` with:
- Implicit sharing (CoW) via `QArrayDataPointer`
- Base64 encoding/decoding
- Percent encoding
- Null vs empty distinction

```rust
pub struct QByteArray {
    data: QSharedVec<u8>,  // CoW wrapper around Vec<u8>
}
```

### QChar

| Option | Crate | Compatible? | Effort |
|--------|-------|-------------|--------|
| `char16_t` | `core::char16_t` (nightly) | Yes | Low |
| `u16` | std | Yes (simplest) | Lowest |

**Recommendation: Use `u16`**

QChar is a simple 16-bit value. No external crate needed.

## 3. Containers

### QList / QVector

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| **Custom implementation** | — | N/A | Medium | MPL-2.0 |
| `Vec<T>` | std | Partial | Medium | MIT |

**Recommendation: Custom implementation with `Vec<T>` backend**

QList and QVector are fundamentally the same in Qt 6 — contiguous storage with CoW.

```rust
pub struct QList<T> {
    data: QSharedVec<T>,  // CoW vector
}

// Alias in Qt6
pub type QVector<T> = QList<T>;
```

Key differences from `Vec<T>`:
- Implicit sharing (CoW)
- `prepend()` is O(1) with free space at beginning
- Different iterator invalidation rules

### QHash

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| **Custom implementation** | — | N/A | Very High | MPL-2.0 |
| `hashbrown` | `hashbrown` | Partial | High | Apache-2.0/MIT |
| `indexmap` | `indexmap` | No (ordered) | — | — |

**Recommendation: `hashbrown` + CoW wrapper**

QHash's span-based architecture with 128-entry spans is unique. `hashbrown` provides:
- High-performance hash table
- Custom hasher support (for Qt's seeded hashing)
- Raw table API (for span-based allocation)

```rust
use hashbrown::HashTable;

pub struct QHash<K, V> {
    table: HashTable<Entry<K, V>>,
    seed: u64,        // Random seed for DoS protection
    spans: Spans,     // Span management
}
```

Key adaptations needed:
- Span-based allocation (128 entries per span)
- Linear probing (already default in hashbrown)
- Seed mixing for hash randomization
- CoW semantics

### QMap

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| **Custom implementation** | — | N/A | Medium | MPL-2.0 |
| `BTreeMap` | std | Yes (with CoW) | Medium | MIT |

**Recommendation: `std::collections::BTreeMap` + CoW wrapper**

Qt's QMap is already a wrapper around `std::map` in C++. Using `BTreeMap` is the natural Rust equivalent.

```rust
use std::collections::BTreeMap;

pub struct QMap<K, V> {
    map: QShared<BTreeMap<K, V>>,  // CoW wrapper around BTreeMap
}
```

### QSet

| Option | Crate | Compatible? | Effort |
|--------|-------|-------------|--------|
| **Custom QSet** | — | N/A | Low |
| `hashbrown::HashSet` | `hashbrown` | Partial | Medium |

**Recommendation: Custom QSet wrapping QHash**

QSet is simply `QHash<T, QHashDummyValue>`. Implementation:

```rust
pub struct QSet<T> {
    hash: QHash<T, ()>,
}
```

### QVarLengthArray

| Option | Crate | Compatible? | Effort |
|--------|-------|-------------|--------|
| `Vec<T>` | std | Partial | Low |

**Recommendation: Custom implementation with inline buffer**

QVarLengthArray pre-allocates inline storage (default 256 elements). This is a simple optimization:

```rust
pub struct QVarLengthArray<T, const PREALLOC: usize = 256> {
    inline_buf: [MaybeUninit<T>; PREALLOC],
    heap_buf: Option<Box<[T]>>,
    size: usize,
    capacity: usize,
}
```

## 4. Meta-Type System

### QMetaType

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| **Custom implementation** | — | N/A | High | MPL-2.0 |
| `anyhow::any` | `anyhow` | No | — | — |
| `std::any::Any` | std | Partial | Medium | MIT |

**Recommendation: Custom implementation**

QMetaType's type interface with construction/copy/move/destruction function pointers is specific to Qt:

```rust
pub struct QMetaTypeInterface {
    // Type info
    alignment: usize,
    size: usize,
    flags: u32,
    name: &'static str,
    
    // Lifetimes
    default_construct: fn(*const QMetaTypeInterface, *mut c_void),
    copy_construct: fn(*const QMetaTypeInterface, *mut c_void, *const c_void),
    move_construct: fn(*const QMetaTypeInterface, *mut c_void, *mut c_void),
    destroy: fn(*const QMetaTypeInterface, *mut c_void),
    
    // Comparison
    equals: fn(*const QMetaTypeInterface, *const c_void, *const c_void) -> bool,
    less_than: fn(*const QMetaTypeInterface, *const c_void, *const c_void) -> bool,
    
    // I/O
    debug_stream: fn(*const QMetaTypeInterface, *mut c_void, *const c_void),
}
```

This vtable pattern cannot be replaced by `std::any::Any` because:
- Qt needs type construction on arbitrary memory (placement new equivalent)
- Qt needs to store types in QVariant without knowing the type at compile time
- Qt's queued connections need type construction at runtime across threads

## 5. Threading and Synchronization

### QMutex

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `parking_lot` | `parking_lot` | Partial | Medium | MIT |
| `std::sync::Mutex` | std | Partial | Low | MIT |
| **Custom with futex** | — | N/A | Medium | MPL-2.0 |

**Recommendation: `parking_lot` + platform-specific optimizations**

`parking_lot` provides:
- Fast mutex with spinlock fallback
- Recursive mutex
- Read-write lock
- Condvar with deadline

Qt's QMutex has futex optimizations on Linux. This requires platform-specific code:

```rust
use parking_lot::{Mutex as ParkingMutex, RwLock, Condvar};

pub struct QMutex {
    inner: ParkingMutex<()>,
}

pub struct QReadWriteLock {
    inner: RwLock<()>,
}

pub struct QWaitCondition {
    cond: Condvar,
    mutex: ParkingMutex<()>,
}
```

### QAtomicInt

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `AtomicI32` | `core::sync::atomic` | Yes | Lowest | MIT |
| `crossbeam-utils` | `crossbeam` | Partial | — | — |

**Recommendation: `core::sync::atomic`**

Rust's standard library atomic operations cover all QAtomicInt operations:
- `fetchAndStoreOrdered` → `fetch_update(Ordering::SeqCst, ...)`
- `testAndSetOrdered` → `compare_exchange(Ordering::SeqCst, ...)`
- `fetchAndAddOrdered` → `fetch_add(Ordering::SeqCst)`
- `ref()`/`deref()` → `fetch_add(1)`/`fetch_sub(1)` + check

### QSemaphore

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `Semaphore` | `semaphore` crate | Partial | Medium | MIT |
| `std::sync::Condvar` | std | Yes | Low | MIT |

**Recommendation: `std::sync::Condvar` + Mutex**

QSemaphore is a counting semaphore. Can be implemented with standard library:

```rust
use std::sync::{Mutex, Condvar};

pub struct QSemaphore {
    inner: Mutex<SemaphoreState>,
    cond: Condvar,
}

struct SemaphoreState {
    available: i64,
    waiters: u32,
}
```

### QThread

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `std::thread` | std | Partial | Medium | MIT |
| `threadpool` | `threadpool` | Partial | Medium | MIT/Apache-2.0 |

**Recommendation: `std::thread` + custom event loop**

QThread wraps OS threads but adds:
- Event loop (`exec()`)
- Thread affinity
- Start/stop/sleep controls

```rust
pub struct QThread {
    inner: Option<std::thread::JoinHandle<()>>,
    event_loop: Arc<Mutex<QEventLoop>>,
    thread_data: Arc<QThreadData>,
}
```

## 6. Networking

### QAbstractSocket (TCP/UDP)

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `mio` | `mio` | Partial | High | MIT |
| `tokio` | `tokio` | Partial | High | MIT |
| `socket2` | `socket2` | Partial | Medium | MIT |

**Recommendation: `mio` + custom event integration**

Qt's socket classes integrate with the Qt event loop. `mio` provides:
- epoll/kqueue/IOCP abstraction
- Non-blocking I/O
- Ready events for read/write

```rust
use mio::{net::TcpStream, Events, Poll, Registry, Token};

pub struct QTcpSocket {
    socket: TcpStream,
    poll: Poll,
    registry: Registry,
    token: Token,
    state: SocketState,
}
```

### QNetworkAccessManager (HTTP)

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `reqwest` | `reqwest` | Partial | Very High | MIT/Apache-2.0 |
| `hyper` | `hyper` | Partial | Very High | MIT |
| `url` | `url` | Partial | Low | MIT/Apache-2.0 |

**Recommendation: Custom implementation**

QNetworkAccessManager is complex:
- Asynchronous request/response model
- Signal/slot API
- Authentication handling
- Cookie management
- Proxy support
- Redirect handling
- MIME type detection

`reqwest` provides the HTTP foundation, but the Qt event-driven API requires significant adaptation.

### QSslSocket (TLS)

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `native-tls` | `native-tls` | Partial | High | MIT/Apache-2.0 |
| `rustls` | `rustls` | Partial | High | MIT/BSD |
| `openssl` | `openssl` | Partial | High | Apache-2.0 |

**Recommendation: `rustls`**

`rustls` is pure Rust, no system dependencies, MIT/BSD licensed:
- TLS 1.2 and 1.3
- Client and server
- Certificate verification

```rust
use rustls::ClientConnection;
use rustls_pemfile::{certs, read_one};

pub struct QSslSocket {
    stream: TcpStream,
    connection: Option<ClientConnection>,
}
```

## 7. JSON

### QJsonDocument / QJsonValue

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `serde_json` | `serde_json` | Partial | High | MIT/Apache-2.0 |
| `serde_cbor` | `serde_cbor` | Partial | Medium | MIT/Apache-2.0 |

**Recommendation: Custom implementation based on `serde_cbor`**

Qt's JSON is built on tinycbor (CBOR). Key differences from `serde_json`:
- `QJsonValue` has 7 types (including Undefined)
- Implicit sharing (CoW)
- Ordered object keys (QMap underneath)

```rust
pub enum QJsonValue {
    Null,
    Bool(bool),
    Double(f64),
    String(QString),
    Array(QJsonArray),
    Object(QJsonObject),
    Undefined,  // Qt-specific
}
```

**Alternative:** Use `serde_json::Value` and add CoW wrapper + Qt-specific types.

## 8. Regular Expressions

### QRegularExpression

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `regex` | `regex` | Partial | High | MIT/Apache-2.0 |
| `pcre2` | `pcre2` | Partial | Medium | MIT |

**Recommendation: `pcre2` crate**

Qt uses PCRE2 internally. The `pcre2` crate wraps libpcre2:
```toml
[dependencies]
pcre2 = "0.24"
```

Key adaptations:
- Qt's regex syntax differs from PCRE2 in some edge cases
- Named capture groups use different syntax
- Unicode handling (Qt uses ICU rules, PCRE2 has its own)

## 9. I/O and File System

### QFile / QIODevice

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `std::fs` | std | Partial | Medium | MIT |
| `filetime` | `filetime` | Partial | Low | MIT |
| `notify` | `notify` | Partial | Medium | MIT |

**Recommendation: `std::fs` + custom abstraction**

QFile wraps standard file I/O with Qt semantics:
- `QIODevice` abstraction (read/write/seek/peek)
- Signals for state changes
- Device abstraction (not just files)

```rust
pub struct QFile {
    inner: Option<File>,  // std::fs::File
    path: QString,
    permissions: QFile::Permissions,
}
```

### QDir

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `std::fs::read_dir` | std | Partial | Medium | MIT |
| `walkdir` | `walkdir` | No (different semantics) | — | — |

**Recommendation: `std::fs` + custom QDir**

QDir provides:
- Path manipulation (absolute, relative, canonical)
- Entry filtering (name filters, filter flags)
- Entry iteration (QDirIterator)
- Symlink handling

```rust
pub struct QDir {
    path: QString,
    filter: QDir::Filter,
    name_filters: Vec<QString>,
    sorting: QDir::SortFlag,
}
```

## 10. Time and Date

### QDate / QTime / QDateTime

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `chrono` | `chrono` | Partial | High | MIT/Apache-2.0 |
| `time` | `time` | Partial | High | MIT |

**Recommendation: Custom implementation**

Qt's time types have specific representations:
- QDate: Julian Day Number (not days since epoch)
- QTime: milliseconds since midnight
- QDateTime: Julian Day + time, with optional timezone

**However**, `chrono` can be used as the internal engine:

```rust
use chrono::{Datelike, Timelike, TimeZone};

pub struct QDate {
    julian_day: i64,
}

impl QDate {
    pub fn from_chrono(date: chrono::NaiveDate) -> Self {
        // Convert NaiveDate to Julian Day Number
    }
}
```

### QTimeZone

| Option | Crate | Compatible? | Effort |
|--------|-------|-------------|--------|
| `chrono-tz` | `chrono-tz` | Partial | Medium |
| `iana-time-zone` | `iana-time-zone` | Partial | Medium |

**Recommendation: `chrono-tz`**

## 11. Image Processing

### QImage

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `image` | `image` | Partial | Very High | MIT/Apache-2.0 |
| `pixel` | `image` internals | Partial | High | MIT |
| `png`/`jpeg` crates | individual | Partial | High | — |

**Recommendation: Custom implementation**

QImage supports 30+ pixel formats, each with different byte layouts. `image` crate covers common formats but not all:
- QImage's Format_Mono (1-bit)
- QImage's Format_Indexed8 (palette-based)
- QImage's ARGB32_PREMUL (premultiplied alpha)
- QImage's RGBA32FPx4 (float)

Internal representation uses `pixman` for pixel operations. Can use `image` crate for I/O and custom code for format conversion.

### QPixmap

| Option | Crate | Compatible? | Effort |
|--------|-------|-------------|--------|
| Custom | — | N/A | High |

QPixmap is a platform-dependent pixel buffer. Requires platform-specific implementation.

## 12. Text and Font Rendering

### QFont

| Option | Crate | Compatible? | Effort | License |
|--------|-------|-------------|--------|---------|
| `fontdb` | `fontdb` | Partial | Medium | MIT |
| `ttf-parser` | `ttf-parser` | Partial | Medium | MIT |
| `rustybuzz` | `rustybuzz` | Partial | Medium | MIT |

**Recommendation: `fontdb` + `rustybuzz` + HarfBuzz FFI**

Qt uses FreeType + HarfBuzz. The Rust equivalents:
- `fontdb` — font database (like QFontDatabase)
- `rustybuzz` — shaping (like HarfBuzz)
- HarfBuzz FFI — for full compatibility

### QPainter / QRasterPaintEngine

| Option | Crate | Compatible? | Effort |
|--------|-------|-------------|--------|
| Custom | — | N/A | Very High |

QPainter is a complex 2D graphics API:
- Paths, fills, strokes
- Composition modes (SourceOver, Multiply, Screen, etc.)
- Clip regions
- Transformations
- Gradients
- Anti-aliasing
- Font rendering
- QPixmap/QImage drawing

**No existing Rust crate provides equivalent functionality.** The `skia-safe` crate (Skia bindings) could be considered but adds a massive dependency.

## 13. Platform-Specific Libraries

### XCB (Linux/X11)

| Option | Compatible? | License |
|--------|-------------|---------|
| `xcb` crate | Yes | MIT |

### Wayland

| Option | Compatible? | License |
|--------|-------------|---------|
| `wayland-client` | Yes | MIT |
| `smithay-client-toolkit` | Yes | MIT |

### Cocoa (macOS)

| Option | Compatible? | License |
|--------|-------------|---------|
| `cocoa` crate | Yes | MIT/Apache-2.0 |
| `objc` crate | Yes | MIT |

### Windows

| Option | Compatible? | License |
|--------|-------------|---------|
| `windows` crate | Yes | MIT |
| `winapi` crate | Yes | MIT/Apache-2.0 |

## 14. Utility Crates

### QLoggingCategory (logging)

| Option | Compatible? | License |
|--------|-------------|---------|
| `tracing` | Partial | MIT |
| `log` | Partial | MIT/Apache-2.0 |

**Recommendation: `tracing`**

```rust
use tracing::{debug, info, warn, error, trace};

pub struct QLoggingCategory {
    inner: tracing::Level,
    filter: tracing::LevelFilter,
}
```

### QUrl

| Option | Compatible? | License |
|--------|-------------|---------|
| `url` | Partial | MIT/Apache-2.0 |

`url` crate handles URL parsing. Qt's QUrl has additional features:
- IDN (Internationalized Domain Names)
- Query string parsing with `QUrlQuery`
- File URL handling

### QUuid

| Option | Compatible? | License |
|--------|-------------|---------|
| `uuid` | Yes | MIT/Apache-2.0 |

## 15. Summary Table

| Component | Recommendation | Effort | External Deps |
|-----------|---------------|--------|---------------|
| QString | Custom | Very High | None |
| QByteArray | Vec<u8> wrapper | Low | None |
| QList/QVector | Custom CoW Vec | Medium | None |
| QHash | hashbrown + CoW | High | hashbrown |
| QMap | BTreeMap + CoW | Medium | None |
| QSet | QHash wrapper | Low | None |
| QVariant | Custom | High | None |
| QMetaType | Custom | High | None |
| QObject | Custom | Very High | None |
| QMutex | parking_lot | Low | parking_lot |
| QThread | std::thread | Medium | None |
| QTcpSocket | mio + custom | High | mio |
| QSslSocket | rustls | High | rustls |
| QNetworkAccessManager | Custom | Very High | None |
| QJsonDocument | Custom (CBOR) | High | None |
| QRegularExpression | pcre2 crate | Medium | pcre2 |
| QFile | std::fs + custom | Medium | None |
| QDir | std::fs + custom | Medium | None |
| QDate/QTime | Custom | Medium | None |
| QImage | Custom | Very High | None |
| QPainter | Custom | Very High | None |
| QFont | fontdb + rustybuzz | High | fontdb, rustybuzz |
| QStringView | Custom (zero-copy) | Low | None |
| QVarLengthArray | Custom | Low | None |

## 16. Crates NOT to Add

These are explicitly excluded:
- **serde** — Qt's JSON is independent, serde integration is optional
- **tokio** — Qt has its own event loop, tokio is not compatible
- **winit** — Qt has its own windowing system
- **glium/vulkano** — Qt has RHI for graphics
- **egui/iced** — These are alternative UI frameworks, not compatible with Qt

## 17. License Compatibility Notes

| License | Compatible with Qt? | Notes |
|---------|-------------------|-------|
| MIT | Yes | |
| Apache-2.0 | Yes | |
| ISC | Yes | |
| BSD-2-Clause | Yes | |
| BSD-3-Clause | Yes | |
| MPL-2.0 | Yes | Qt's own license |
| LGPL-2.1 | Yes | Qt is LGPL |
| GPL-2.0 | Partial | Only for GPL-licensed Qt |
| GPL-3.0 | Partial | Only for GPL-licensed Qt |

When selecting crates, prefer MIT/Apache-2.0 licensed crates for maximum compatibility.
