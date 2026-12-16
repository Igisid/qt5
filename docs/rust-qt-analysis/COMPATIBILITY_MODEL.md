# Compatibility Model — Source, ABI, Runtime, and Tooling Compatibility

## 1. Compatibility Dimensions

This document defines four distinct dimensions of compatibility that must be analyzed separately.

| Dimension | Definition | Achievability |
|-----------|-----------|---------------|
| **Source** | Existing Qt source code compiles without changes | Medium-High |
| **Binary ABI** | Existing Qt binaries link and work with Rust implementation | Very Low |
| **Runtime** | Existing Qt applications behave identically | Medium |
| **Tooling** | Existing CMake workflows, moc, uic, rcc work | Medium |

**Critical insight:** Source compatibility does NOT imply ABI compatibility. These are independent objectives.

## 2. Source Compatibility

### Definition

A Rust-based Qt implementation provides source compatibility if:
- An application written for Qt 6 compiles without changes
- All Qt public headers are present and syntactically compatible
- Template instantiations resolve correctly
- Macro expansion is identical

### What Must Be Preserved

#### 2.1 Class Names and Namespaces

```cpp
// MUST be identical:
namespace Qt { namespace Global { constexpr auto globalValue = 42; } }
class QLabel : public QWidget { ... };
enum class Qt::Global::Key { Key_A, Key_B };
```

#### 2.2 Public Function Signatures

```cpp
// MUST preserve:
// - Function name
// - Parameter types (including template parameters)
// - Return types
// - const-ness
// - volatile-ness
// - Reference/pointer qualifiers
// - Default arguments
// - Exception specifications (if any)
```

#### 2.3 Constructors and Destructors

```cpp
// MUST preserve:
// - Constructor signatures (including delegating constructors)
// - Destructor virtual-ness
// - noexcept specifications
// - Default/delete status
```

#### 2.4 Operators

```cpp
// MUST preserve operator overloads:
QString operator+(const QString &, const QString &);
bool operator==(const QByteArray &, const char *);
QVector<int> operator+(const QVector<int> &, const QVector<int> &);
```

#### 2.5 Inheritance and Virtual Behavior

```cpp
// MUST preserve:
// - Full inheritance hierarchy
// - Virtual method signatures
// - Pure virtual (= 0) vs regular virtual
// - Override/final specifiers (compile-time only)
// - Virtual table layout (for source compatibility with template code)
```

#### 2.6 Templates

```cpp
// Templates are the hardest to preserve:
// - Template parameter types must be identical
// - Template argument deduction must match
// - SFINAE constraints must be equivalent
// - Requires C++ headers to be source-compatible
```

#### 2.7 Qt Macros

```cpp
// ALL Qt macros must expand identically:
Q_OBJECT
Q_GADGET
Q_PROPERTY(...)
Q_ENUM(...)
Q_FLAG(...)
Q_SIGNALS / Q_SLOT
Q_INVOKABLE
Q_GADGET_EXPORT()
QT_EXPORT / QT_IMPORT
```

#### 2.8 Signals and Slots

```cpp
// Signal/slot syntax must compile:
connect(sender, &Sender::mySignal, receiver, &Receiver::mySlot);
connect(sender, SIGNAL("mySignal(int)"), receiver, SLOT("mySlot(int)"));
```

#### 2.9 Properties and Meta-Object

```cpp
// Property access must work:
QMetaProperty prop = metaObject()->property(i);
prop.read(obj);
prop.write(obj, value);
```

### Source Compatibility Strategies

| Strategy | Pros | Cons |
|----------|------|------|
| **C++ headers only, Rust implementation** | Headers stay C++, implementation is Rust | Need C++/Rust FFI bridge |
| **Rust with CXX-generated headers** | Clean FFI | May not match Qt macro syntax |
| **C++ compatibility wrappers** | Full source compatibility | More C++ to maintain |

**Recommendation:** Use C++ compatibility headers with Rust backend. This is the only approach that guarantees full source compatibility for all Qt applications.

## 3. ABI Compatibility

### Definition

Binary ABI compatibility means:
- Pre-compiled Qt applications link against `libQt6Core.so` from our implementation
- Virtual method dispatch works correctly
- Object layout is identical
- Size/alignment of types matches
- Exception handling is compatible
- RTTI is compatible

### Why ABI Compatibility Is Extremely Difficult

#### 3.1 C++ Object Layout

```cpp
class QWidget : public QObject, public QPaintDevice {
    // Multiple inheritance → vtable layout matters
    // QWidgetPrivate d-pointer → object layout matters
    virtual void paintEvent(QPaintEvent *);  // Virtual dispatch
    virtual void customEvent(QEvent *);      // Virtual dispatch
};
```

The **virtual table layout** is ABI:
1. First base class vtable (`QObject`)
2. Second base class vtable (`QPaintDevice`)
3. Virtual method order is implementation-defined but must be stable

#### 3.2 Virtual Method Tables

```cpp
// vtable layout for QWidget:
// [0] QObject::metaObject()
// [1] QObject::qt_metacast()
// [2] QObject::qt_metacall()
// [3] QObject::~QObject()
// [4] QObject::event()
// ...
// [N] QWidget::paintEvent()
// [N+1] QWidget::customEvent()
// ...
// QWidget vtable:
// [0] QObject vtable...
// [M] QWidget::x()
// [M+1] QWidget::y()
```

Rust cannot generate C++ vtables natively. Options:
1. **C++ wrapper classes** — thin C++ classes that delegate to Rust
2. **LLVM IR generation** — generate .ll files with correct vtable layout
3. **Manual vtable assembly** — write vtables in inline assembly

#### 3.3 Multiple Inheritance

```cpp
class QQuickItem : public QObject, public QQmlParserStatus {
    // QObject vtable + QQmlParserStatus vtable
};
```

Rust has no multiple inheritance. Each base class needs a C++ wrapper.

#### 3.4 Templates

```cpp
// Templates are instantiated by the C++ compiler, not our library
// Template ABI depends on the calling application's compiler
// Cannot be implemented in a shared library
```

Templates require the source code to be available at compile time. They CANNOT be implemented in a shared library.

#### 3.5 Exception Handling

```cpp
// Qt throws exceptions in some cases:
// - QException in async operations
// - std::bad_alloc from memory allocation
// Qt's exception model must be compatible
```

Rust panics and C++ exceptions are NOT compatible at the ABI level.

#### 3.6 RTTI

```cpp
// typeid() must return identical results:
typeid(*widget) == typeid(QPushButton)  // Must be true
```

Rust has no RTTI. C++ wrappers must provide RTTI-compatible types.

#### 3.7 Memory Ownership

```cpp
// Qt's parenting system creates implicit ownership:
parent->addChild(child);  // child's lifetime managed by parent
// delete parent → delete child

// Rust's ownership model differs fundamentally
// Must be mediated through C++ wrappers
```

### ABI Compatibility Assessment

| Component | ABI Compatible? | Effort |
|-----------|----------------|--------|
| Value types (QSize, QPoint) | Yes, if layout matches | Medium |
| QObject-derived classes | No (multiple inheritance, vtable) | Very High |
| Templates | Not applicable (compile-time) | N/A |
| Free functions | Yes, with C ABI | Low |
| Static methods | Yes, with C ABI | Low |
| Operators | No (C++ syntax) | N/A |

**Conclusion:** ABI compatibility requires C++ wrapper classes for EVERY QObject-derived type. This is non-trivial but achievable.

## 4. Runtime Compatibility

### Definition

Runtime compatibility means:
- Qt applications behave identically at runtime
- Signal/slot connections work the same way
- Event processing order is identical
- Property bindings resolve the same way
- QML evaluation produces identical results
- Rendering output matches (pixel-identical for raster)

### Runtime Compatibility Factors

#### 4.1 Signal/Slot Semantics

```cpp
// Direct connection: executed immediately
// Queued connection: posted to event loop
// Blocking queued: queued + wait
// Auto: direct if same thread, queued otherwise
// Unique: no duplicate connections
```

All these semantics must be preserved.

#### 4.2 Event Processing Order

```cpp
// Event priority matters:
// High priority events processed before low priority
// Posted events are ordered by priority
// Spontaneous events (from window system) have specific priority
```

#### 4.3 Thread Affinity

```cpp
// QObject::thread() must return the same thread
// moveToThread() must work correctly
// Queued connections must cross thread boundaries correctly
```

#### 4.4 Object Parenting

```cpp
// Parent-child lifetime management
// Parent takes ownership of children
// Child events (ChildAdded, ChildRemoved, ChildPolished)
```

#### 4.5 Property Bindings

```cpp
// Binding evaluation order
// Cycle detection in bindings
// Lazy vs eager evaluation
// Binding revision system
```

#### 4.6 Rendering Output

```cpp
// QPainter output must be pixel-identical
// Font rendering must match
// Color space handling must match
// Anti-aliasing must match
```

**Runtime compatibility is achievable** if the implementation faithfully reproduces Qt behavior. Differential testing is the key verification method.

## 5. Tooling Compatibility

### Definition

Tooling compatibility means:
- CMake `find_package(Qt6 COMPONENTS Core)` works
- `Qt6::Core` target works
- AUTOMOC works
- moc, uic, rcc work
- Plugin loading works
- QML module imports work

### Tooling Compatibility Assessment

| Tool | Must Be Compatible With Original? | Can Be Reimplemented? |
|------|-----------------------------------|----------------------|
| **CMake config** | Yes | Yes, generate compatible CMake files |
| **moc** | Partially | Yes, compatible moc in Rust |
| **uic** | Partially | Yes, compatible uic in Rust |
| **rcc** | Partially | Yes, compatible rcc in Rust |
| **syncqt** | Yes | Yes, header sync in Rust |
| **qmltyperegistrar** | Yes | Yes, compatible in Rust |
| **Plugin discovery** | Yes | Yes, same directory structure |

## 6. Compatibility Goals and Tradeoffs

### Goal 1: Source Compatibility (Primary)

**Approach:**
- C++ public headers that are source-compatible with Qt 6
- Rust implementation behind C++/Rust FFI boundary
- C++ wrapper classes for QObject-derived types

**Result:**
- Existing Qt applications compile without changes
- Applications are linked against Rust-based Qt libraries
- Runtime behavior may differ in edge cases (requires testing)

### Goal 2: ABI Compatibility (Secondary, More Demanding)

**Approach:**
- C++ wrapper classes with identical vtable layout
- LLVM IR generation for vtables
- Manual vtable assembly for critical types

**Result:**
- Pre-compiled binaries link directly
- No recompilation needed
- Much higher implementation complexity

### Goal 3: Source + ABI Compatibility (Stretch Goal)

**Approach:**
- Full C++ compatibility layer
- Identical headers + identical ABI
- All QObject-derived types wrapped

**Result:**
- Maximum compatibility
- Maximum implementation complexity
- May not be feasible for all Qt modules

## 7. Recommended Compatibility Approach

### Layered Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     Application Source Code                  │
│                     (no changes required)                    │
└──────────────────────────┬──────────────────────────────────┘
                           │
                           ▼
┌─────────────────────────────────────────────────────────────┐
│               C++ Compatibility Layer                        │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐                  │
│  │ Qt headers│  │ Wrappers │  │ FFI stubs│                  │
│  │ (public) │→ │(C++ only)│  │(C++→Rust)│                  │
│  └──────────┘  └──────────┘  └────┬─────┘                  │
└────────────────────────────────────┼────────────────────────┘
                                     │
                                     ▼
┌─────────────────────────────────────────────────────────────┐
│                    Rust Implementation                       │
│  ┌─────────┐ ┌──────────┐ ┌──────────┐ ┌────────────────┐  │
│  │ qt-core │ │ qt-gui   │ │ qt-quick │ │ qt-widgets    │  │
│  │ qt-meta │ │ qt-network││ qt-event │ │ qt-thread     │  │
│  └─────────┘ └──────────┘ └──────────┘ └────────────────┘  │
└─────────────────────────────────────────────────────────────┘
```

### Key Principles

1. **C++ headers are the contract** — they must compile with any Qt application
2. **Rust is behind the FFI boundary** — implementation language is hidden
3. **C++ wrappers are thin** — they exist only for vtable/ABI compatibility
4. **Value types can be Rust-native** — if layout is preserved, they work
5. **QObject types need C++ wrappers** — for inheritance/vtable compatibility

## 8. What Cannot Be Preserved

| Feature | Why Not |
|---------|---------|
| Template instantiation | Templates are compile-time, not runtime |
| Inline function bodies | Must be in headers, may differ in Rust |
| constexpr functions | Rust has different constexpr semantics |
| Private API usage | Private APIs are not compatibility contracts |
| Compiler-specific extensions | MSVC __declspec, GCC attributes |

## 9. Compatibility Testing Strategy

### Source Compatibility Tests

```bash
# Compile a known Qt application against both implementations
g++ -o test_app test_app.cpp -lQt6Core -lQt6Gui
# Compare compilation output (errors, warnings, binary size)
```

### ABI Compatibility Tests

```bash
# Run existing Qt application with Rust Qt libraries
LD_LIBRARY_PATH=./rust-qt/lib ./existing_qt_app
# Compare behavior, output, crash reports
```

### Runtime Compatibility Tests

```bash
# Differential testing:
# Run same test with original Qt and Rust Qt
# Compare:
# - Exit codes
# - Stdout/stderr
# - Rendered output (pixel comparison)
# - Performance metrics
# - Memory usage
```
