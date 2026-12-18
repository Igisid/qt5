# QObject Lifecycle and Parent-Child Ownership

## 1. Architecture Overview

### 1.1 Layered Design

```
┌─────────────────────────────────────────────────────────────┐
│ C++ User Code (TestObject, MyClass, etc.)                    │
│     `new TestObject(parent)`                                 │
└─────────────────────────────────────────────────────────────┘
                            │
                            ▼
┌─────────────────────────────────────────────────────────────┐
│ QObject (C++ wrapper — QObject.h + qobject_compat.cpp)       │
│     - d_ptr (QObjectData*)                                   │
│     - parent(), setParent()                                  │
│     - virtual ~QObject() — recursive child deletion          │
└─────────────────────────────────────────────────────────────┘
                            │ FFI calls
                            ▼
┌─────────────────────────────────────────────────────────────┐
│ Rust QObject Registry (qobject.rs + qobject_ffi.rs)          │
│     - RegistryInner (HashMap<ObjectId, QObjectState>)        │
│     - Global OnceLock<Mutex<...>>                            │
│     - C ABI: qobject_register, qobject_begin_destroy, etc.   │
└─────────────────────────────────────────────────────────────┘
```

### 1.2 Ownership Model

- **Rust owns the authoritative object-relationship graph.** The registry tracks every live QObject by its C++ pointer address (`usize`), parent-child relationships, and destruction state.
- **C++ owns the actual QObject instances.** Rust never calls `delete` or `free` on C++ pointers. The C++ destructor handles all memory deallocation.
- **C++ pointers are opaque identity values.** Rust stores them as `usize` (not `*mut c_void`) to ensure `Send`+`Sync` compliance for the `Mutex<RegistryInner>`.

## 2. Rust State Representation

### 2.1 QObjectState

```rust
pub(crate) struct QObjectState {
    pub(crate) object_id: ObjectId,  // Monotonic counter (u64)
    pub(crate) cpp_ptr: usize,       // Opaque C++ QObject pointer
    pub(crate) parent_id: Option<ObjectId>,
    pub(crate) children: Vec<ObjectId>,
    pub(crate) thread_id: u64,
    pub(crate) destructing: bool,
}
```

### 2.2 RegistryInner

```rust
pub(crate) struct RegistryInner {
    objects: HashMap<ObjectId, QObjectState>,
    next_id: ObjectId,
}
```

The registry is a global `OnceLock<Mutex<RegistryInner>>`, initialized on first FFI access.

## 3. Object Registration

### 3.1 Construction Flow

When C++ code does `new TestObject(parent)`:

1. C++ allocator calls `::operator new(sizeof(TestObject))`.
2. C++ `TestObject(parent)` constructor runs → calls `QObject(parent)`.
3. `QObject` constructor:
   - Allocates `QObjectData` on the heap.
   - Sets `d_ptr->q_ptr = this`, `d_ptr->parent = parent`.
   - Calls `qobject_register(this, parent)`.
4. Rust's `qobject_register`:
   - Checks if `cpp_ptr` is already registered (from previous test iteration). If so, cleans up old entry.
   - Creates new `QObjectState` with `cpp_ptr`, `thread_id`, empty `children`.
   - If `parent != 0`, looks up parent's `ObjectId` and calls `set_parent`.

### 3.2 Parent-Child Link

`set_parent(child_id, Some(parent_id))`:
1. Validates child pointer is non-null.
2. Rejects self-parent (`child == parent`).
3. If parent is provided:
   - Checks parent exists in registry.
   - Checks parent is NOT a descendant of child (cycle detection).
   - Removes child from old parent's `children` list.
   - Adds child to new parent's `children` list.

## 4. Destruction Protocol

### 4.1 Independent Child Destruction

When a child is deleted independently (`delete child`):

1. C++ destructor calls `qobject_begin_destroy(child_ptr)`.
2. Rust finds child in registry, marks it as destructing, returns child count.
3. Loop: calls `qobject_take_next_child` for each child.
4. Each child's C++ destructor runs (recursive).
5. After loop, C++ destructor calls `qobject_unregister_child(parent_ptr)`.

### 4.2 Child Self-Destruction

When a child deletes itself (`delete child`, where parent still alive):

1. C++ destructor calls `qobject_begin_destroy(child_ptr)`.
2. Rust returns 0 (no children).
3. C++ calls `qobject_unregister_child(child_ptr)`.
4. Rust removes child from registry AND from parent's `children` list.

### 4.3 Parent Destruction

When a parent is deleted (`delete parent`):

1. C++ destructor calls `qobject_begin_destroy(parent_ptr)`.
2. Rust marks parent as destructing, returns `child_count`.
3. Loop `child_count` times:
   - `qobject_take_next_child(parent_ptr)` returns next child's cpp_ptr.
   - `delete` on that pointer → triggers child's destructor.
   - Child's destructor calls `qobject_unregister_child(child_ptr)`.
4. After loop, C++ calls `qobject_unregister_child(parent_ptr)`.
5. Rust removes parent from registry.

## 5. Cycle Detection

Two complementary checks prevent cyclic parent-child graphs:

### 5.1 is_true_ancestor(new_parent, child)
Walks up from child's **grandparent** to check if `new_parent` is already an ancestor of `child`. Skips the direct parent to avoid false positives when setting the same parent.

### 5.2 is_descendant_of(new_parent, child)
Walks up from new_parent's parent chain to check if `child` is already a descendant. Catches the case where `child` is at the root (no parent) but `new_parent` is already `child`'s descendant.

```
Example: A → B (A is B's parent)
When B->setParent(A) is called:
- is_true_ancestor(A, B) starts from B's parent (A), skips it → no cycle detected ✓
- This correctly allows "no-op" parent reassignment.

When A->setParent(B) is called:
- is_true_ancestor(B, A): A has no parent → returns false
- is_descendant_of(B, A): starts from B's parent (A) → walks up from A's parent (None) → returns false
Wait — this would allow the cycle! The bug was that we needed BOTH checks.

Actually: is_descendant_of(B, A) checks if A is an ancestor of B by walking
up from B's parent. B's parent is A, so we check if A is in the chain starting
from A's parent. Since A has no parent, we return false.

The CORRECT fix is: is_descendant_of checks if `n` (new parent) is a descendant
of `c` (child). Walking up from `n`'s parent to see if we reach `c`.

For A->setParent(B): n=B, c=A.
- Walk up from B's parent (A). If A == c, return true.
- This catches the cycle! ✓
```

## 6. Thread Safety

### 6.1 Registry Access

The global `OnceLock<Mutex<RegistryInner>>` provides:
- **Lazy initialization** on first FFI call.
- **Mutex-based mutual exclusion** for all read/write operations.
- **Thread-safe** via `OnceLock::get_or_init()` which is guaranteed to initialize exactly once.

### 6.2 Thread Restrictions (Documented, Not Implemented)

QObject records the creating thread's ID (`std::thread::current().id()`). Full QThread integration (moveToThread, thread() returning QThread*, thread affinity enforcement) is **not** implemented.

The `QFfiStatus::QObjectThreadViolation` error code is defined for future use.

## 7. FFI Safety

### 7.1 Panic Boundary

All FFI functions are wrapped in `std::panic::catch_unwind`. A panic inside Rust will return a safe default value (typically `0` or `0 as c_int`) and **never** propagate across the FFI boundary.

### 7.2 No Unsound Unsafe

The only `unsafe` operations are:
- `OnceLock::get_or_init()` — safe per Rust documentation.
- `Mutex::lock()` — safe per Rust documentation.
- Casting between `*mut c_void`/`void*` and `usize` — documented as opaque identity.

## 8. Unsupported Features

The following QObject features are **not** implemented and are documented as unsupported:

| Feature | Reason | Future Phase |
|---------|--------|-------------|
| QMetaObject / Q_OBJECT / moc | Requires meta-object code generation | Separate crate |
| Signals and slots | Requires connection system architecture | qt-object (phase 2) |
| Q_PROPERTY / property system | Requires meta-object integration | qt-object (phase 2) |
| Q_INVOKABLE / dynamic calls | Requires meta-object integration | qt-object (phase 2) |
| deleteLater() / deferred delete | Requires event loop | qt-event crate |
| QThread / thread affinity | Requires QThread implementation | qt-thread crate |
| qobject_cast / dynamic casting | Requires meta-object integration | qt-object (phase 2) |
| findChild / findChildren | Requires traversal algorithm | Part of lifecycle |
| Timers (startTimer, killTimer) | Requires event loop | qt-event crate |
| Event filters | Requires event system | qt-event crate |
| objectName / dumpObjectTree | Requires QString | Depends on QString |
| blockSignals / signalsBlocked | Requires signal system | qt-object (phase 2) |

## 9. Deviations from Qt

1. **No `QObjectData` base class** — Qt uses `QObjectData` as a base class with `q_ptr` and `parent` fields. Our implementation keeps `QObjectData` as a C++ struct embedded in the QObject class.
2. **No `isDeletingChildren` flag** — Rust tracks destruction state via the `destructing` field, but C++ does not use this flag.
3. **No `postedEvents` counter** — Qt tracks posted events per QObject. Not implemented.
4. **No `metaObject` pointer** — Qt's `QObjectData` has a `metaObject` field. Omitted since meta-object system is unsupported.
5. **Child iteration uses LIFO** — `take_first_child` pops from the end of the `children` vector (Rust's `Vec::pop`). Qt uses a forward iteration order. This is **not** a correctness issue — all children are deleted regardless of order.
6. **Source compatibility only** — Binary ABI compatibility with Qt's QObject is **not** targeted. The vtable layout, `QObjectData` structure, and memory layout differ from Qt.
