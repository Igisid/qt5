#ifndef QTRUST_QT_CORE_QOBJECT_H
#define QTRUST_QT_CORE_QOBJECT_H

#include <cstddef>
#include <cstdint>

// ---------------------------------------------------------------------------
// Visibility macro — staticlib, all symbols exported
// ---------------------------------------------------------------------------
#define QTRUST_QOBJECT_EXPORT

// ---------------------------------------------------------------------------
// Q_DISABLE_COPY macro — prevents copy ctor and copy assignment
// ---------------------------------------------------------------------------
#define Q_DISABLE_COPY(Class) \
    Class(const Class&) = delete; \
    Class& operator=(const Class&) = delete;

// ---------------------------------------------------------------------------
// Forward declarations
// ---------------------------------------------------------------------------

struct QObjectData;
class QObject;

// ---------------------------------------------------------------------------
// C ABI — Rust QObject registry interface
// ---------------------------------------------------------------------------

extern "C" {

/**
 * Register a QObject with the Rust registry.
 *
 * Called automatically from the C++ QObject constructor.
 * The caller must NOT call this function directly.
 *
 * @param obj    Pointer to the QObject instance.
 * @param parent Pointer to the parent QObject, or nullptr.
 */
QTRUST_QOBJECT_EXPORT void qobject_register(std::uintptr_t obj, std::uintptr_t parent);

/**
 * Mark an object as destructing and return the number of children
 * that still need to be deleted.
 *
 * Called from the C++ QObject destructor.
 *
 * @param obj  Pointer to the QObject being destroyed.
 * @return     Number of children that need to be deleted.
 */
QTRUST_QOBJECT_EXPORT int qobject_begin_destroy(std::uintptr_t obj);

/**
 * Take the next child pointer for destruction.
 *
 * Called from the C++ destructor in a loop.
 *
 * @param obj  Pointer to the parent QObject.
 * @return     Pointer to the child QObject to delete, or 0 (nullptr).
 */
QTRUST_QOBJECT_EXPORT std::uintptr_t qobject_take_next_child(std::uintptr_t obj);

/**
 * Unregister a child from the Rust registry after it has been deleted.
 *
 * Called from the C++ child's destructor.
 *
 * @param child  Pointer to the deleted child QObject.
 */
QTRUST_QOBJECT_EXPORT void qobject_unregister_child(std::uintptr_t child);

/**
 * Set the parent of an object at runtime.
 *
 * @param obj        Pointer to the object.
 * @param parent     New parent pointer, or 0.
 * @return           0 on success, non-zero error code on failure.
 *
 * Error codes:
 *   1 - QObjectInvalidHandle
 *   2 - QObjectInvalidParent
 *   3 - QObjectCycleDetected
 *   4 - QObjectThreadViolation
 */
QTRUST_QOBJECT_EXPORT int qobject_set_parent(std::uintptr_t obj, std::uintptr_t parent);

/**
 * Get the parent of an object.
 *
 * @param obj  Pointer to the object.
 * @return     Parent pointer, or 0 if none.
 */
QTRUST_QOBJECT_EXPORT std::uintptr_t qobject_get_parent(std::uintptr_t obj);

/**
 * Check if an object is still valid (registered in the Rust registry).
 *
 * @param obj  Pointer to the object.
 * @return     1 if valid, 0 otherwise.
 */
QTRUST_QOBJECT_EXPORT int qobject_is_valid(std::uintptr_t obj);

/**
 * Get the number of children for an object (as tracked by Rust).
 *
 * @param obj  Pointer to the object.
 * @return     Child count.
 */
QTRUST_QOBJECT_EXPORT int qobject_child_count(std::uintptr_t obj);

} // extern "C"

// ---------------------------------------------------------------------------
// QObjectData — internal data structure
// ---------------------------------------------------------------------------

/**
 * Minimal QObjectData for the relationship graph.
 *
 * Mirrors a subset of Qt's QObjectPrivate::QObjectData:
 * - `q_ptr`: back-pointer to the QObject
 * - `parent`: C++-side parent pointer (mirrors Rust registry)
 *
 * @note The Rust registry is the authoritative source for the
 *       parent-child graph. QObjectData.parent is kept in sync
 *       by the C++ wrapper.
 */
struct QTRUST_QOBJECT_EXPORT QObjectData {
    QObjectData() : q_ptr(nullptr), parent(nullptr) {}

    virtual ~QObjectData() = default;

    /// Back-pointer to the QObject.
    QObject *q_ptr;

    /// C++-side parent pointer (mirrors Rust registry).
    QObject *parent;
};

// ---------------------------------------------------------------------------
// QObject — C++ compatibility wrapper
// ---------------------------------------------------------------------------

/**
 * Minimal Qt-compatible QObject C++ class.
 *
 * ## Supported features
 *
 * - Construction with optional parent: `QObject(QObject *parent = nullptr)`
 * - Virtual destructor with recursive child destruction
 * - Parent/child management: `parent()`, `setParent(QObject *)`
 * - Parent-child ownership: destroying a parent destroys all children
 * - Independent child destruction: destroys child and removes from parent
 * - Reparenting: removes child from old parent, adds to new parent
 * - Cyclic relationship rejection: `setParent` returns error code
 *
 * ## Unsupported features (documented, not stubbed)
 *
 * - QMetaObject / Q_OBJECT / moc
 * - Signals and slots
 * - Q_PROPERTY / property system
 * - Q_INVOKABLE / dynamic calls
 * - deleteLater() / event loop
 * - QThread / thread affinity (only thread-id tracking)
 * - qobject_cast / dynamic casting
 * - findChild / findChildren
 * - timers
 * - event filters
 * - objectName
 * - dumpObjectTree / dumpObjectInfo
 * - blockSignals / signalsBlocked
 *
 * ## Architecture
 *
 * ```
 *  C++ user code
 *       │
 *       ▼
 *  QObject (this header — thin wrapper, fully virtual vtable)
 *       │
 *       ▼  FFI calls (qobject_register, qobject_begin_destroy, ...)
 *  qt-core/Rust (owns the relationship graph)
 * ```
 *
 * ## Object lifetime model
 *
 * 1. **Construction**: `new TestObject(parent)` calls C++ constructor,
 *    which calls `qobject_register(obj, parent)` to register in Rust.
 *    Rust inserts the object into the global registry and sets up
 *    the parent-child link if parent is found.
 *
 * 2. **Parent-child ownership**: Rust maintains the authoritative graph.
 *    Each QObjectState has `parent_id` and `children` fields.
 *
 * 3. **Independent child destruction**: When a child is deleted,
 *    its C++ destructor calls `qobject_unregister_child` which removes
 *    the child from Rust's registry and from its parent's children list.
 *
 * 4. **Parent destruction**: The C++ destructor calls `qobject_begin_destroy`
 *    to get the child count, then iteratively calls `qobject_take_next_child`
 *    to get each child pointer and `delete`s it. Each child's destructor
 *    calls `qobject_unregister_child`. Finally, the parent calls
 *    `qobject_unregister_child` on itself.
 *
 * ## Thread model
 *
 * QObject records the creating thread's ID.  Thread-affinity checks
 * are performed during `setParent`.  Full QThread integration
 * (moveToThread, thread() returning QThread*) is **not** implemented.
 *
 * ## ABI compatibility
 *
 * This implementation targets **source compatibility** with Qt QObject.
 * Binary ABI compatibility with the original Qt QObject is **not**
 * guaranteed — the vtable layout and QObjectData structure differ.
 */
class QTRUST_QOBJECT_EXPORT QObject {
    Q_DISABLE_COPY(QObject)

public:
    /**
     * Construct a QObject with an optional parent.
     *
     * @param parent  Parent QObject, or nullptr.
     *
     * Construction protocol:
     * 1. Allocate QObjectData on the heap.
     * 2. Set d_ptr->q_ptr = this, d_ptr->parent = parent.
     * 3. Call qobject_register(this, parent) to register in Rust.
     *    Rust finds the parent (if already constructed) and sets up
     *    the parent-child relationship in the global registry.
     */
    explicit QObject(QObject *parent = nullptr);

    /**
     * Virtual destructor.
     *
     * Destruction protocol (orchestrated by the C++ destructor):
     * 1. Notify Rust: qobject_begin_destroy(this) — marks the object
     *    as destructing and returns the number of children.
     * 2. Delete all children: iterate, qobject_take_next_child(child_ptr),
     *    delete child_ptr. Each child's destructor unregisters itself.
     * 3. Unregister self: qobject_unregister_child(this).
     * 4. Destroy QObjectData.
     */
    virtual ~QObject();

    /// Get the parent QObject.
    QObject *parent() const noexcept;

    /// Set the parent QObject at runtime.
    ///
    /// @param parent  New parent, or nullptr.
    /// @return 0 on success, non-zero error code on failure.
    ///
    /// Error codes (QFfiStatus from qt-ffi):
    ///   1 - QObjectInvalidHandle
    ///   2 - QObjectInvalidParent
    ///   3 - QObjectCycleDetected
    ///   4 - QObjectThreadViolation
    int setParent(QObject *parent);

    /**
     * Get the number of children (C++-side count from Rust registry).
     */
    int childrenCount() const;

    /// Pointer to the internal data — exposed for FFI access.
    QObjectData *d_ptr;

protected:
    /**
     * Protected constructor for derived classes with pre-allocated data.
     *
     * @param dd      Reference to a pre-allocated QObjectData.
     * @param parent  Parent QObject, or nullptr.
     *
     * @note This constructor is for internal / advanced use only.
     *       Derived classes should use the public constructor path.
     */
    QObject(QObjectData &dd, QObject *parent = nullptr);

private:
    /// Internal helper for setting parent (used by constructor).
    void setParentInternal(QObject *parent);
};

#endif // QTRUST_QT_CORE_QOBJECT_H
