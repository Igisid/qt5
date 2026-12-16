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
// FFI function declarations — provided by qt-object staticlib
// ---------------------------------------------------------------------------

extern "C" {

/**
 * Create a new QObject with an optional parent.
 *
 * @param parent  Pointer to the parent QObject, or nullptr.
 * @return        Pointer to the newly created QObject, or nullptr on failure.
 *
 * The caller owns the returned QObject and must eventually delete it
 * through normal C++ deletion (which invokes the QObject destructor).
 *
 * @note This function is thread-safe with respect to registry access.
 */
QTRUST_QOBJECT_EXPORT void *qobject_new(void *parent);

/**
 * Mark an object as destructing and return the number of children
 * that still need to be deleted.
 *
 * The object remains registered so qobject_take_next_child continues
 * to work for its remaining children.
 *
 * @param obj  Pointer to the QObject being destroyed.
 * @return     Number of children that need to be deleted.
 */
QTRUST_QOBJECT_EXPORT int qobject_begin_destroy(void *obj);

/**
 * Take the next child pointer for destruction.
 *
 * Returns the C++ pointer that the caller must delete.  Returns nullptr
 * when there are no more children to delete.
 *
 * @param obj  Pointer to the parent QObject.
 * @return     Pointer to the child QObject to delete, or nullptr.
 */
QTRUST_QOBJECT_EXPORT void *qobject_take_next_child(void *obj);

/**
 * Unregister a child from the Rust registry after it has been deleted.
 *
 * Called by the child's QObject destructor (via qobject_unregister_child).
 *
 * @param child  Pointer to the deleted child QObject.
 */
QTRUST_QOBJECT_EXPORT void qobject_unregister_child(void *child);

/**
 * Set the parent of an object.
 *
 * @param obj        Pointer to the object.
 * @param parent     New parent pointer, or nullptr.
 * @return           0 on success, non-zero error code on failure.
 *
 * Error codes:
 *   1 - QObjectInvalidHandle
 *   2 - QObjectInvalidParent
 *   3 - QObjectCycleDetected
 *   4 - QObjectThreadViolation
 */
QTRUST_QOBJECT_EXPORT int qobject_set_parent(void *obj, void *parent);

/**
 * Get the parent of an object.
 *
 * @param obj  Pointer to the object.
 * @return     Parent pointer, or nullptr if none.
 */
QTRUST_QOBJECT_EXPORT void *qobject_get_parent(void *obj);

/**
 * Check if an object is still valid (registered in the Rust registry).
 *
 * @param obj  Pointer to the object.
 * @return     1 if valid, 0 otherwise.
 */
QTRUST_QOBJECT_EXPORT int qobject_is_valid(void *obj);

/**
 * Get the number of children for an object (as tracked by Rust).
 *
 * @param obj  Pointer to the object.
 * @return     Child count.
 */
QTRUST_QOBJECT_EXPORT int qobject_child_count(void *obj);

} // extern "C"

// ---------------------------------------------------------------------------
// QObjectData — internal data structure (mirrors QObjectPrivate subset)
// ---------------------------------------------------------------------------

/**
 * Minimal QObjectData for the relationship graph.
 *
 * This is a lightweight base structure that the QObject C++ class
 * embeds.  It tracks the C++-side parent pointer and the list of
 * child QObject pointers managed by the Rust registry.
 *
 * @note The Rust registry is the authoritative source for the parent-child
 *       graph.  QObjectData.children tracks the opaque handles returned by
 *       qobject_new so the parent can properly delete its children.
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
 * This class provides source-level compatibility with the Qt QObject API
 * for the implemented subset (construction, destruction, parenting).
 *
 * ## Supported features
 *
 * - Construction with optional parent: `QObject(QObject *parent = nullptr)`
 * - Virtual destructor
 * - Parent/child management: `parent()`, `setParent(QObject *)`
 * - Parent-child ownership: destroying a parent destroys children
 * - Independent child destruction
 * - Reparenting
 * - Cyclic relationship rejection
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
 * These features require the meta-object system, event loop, and threading
 * infrastructure, which are implemented in later phases.
 *
 * ## Architecture
 *
 * ```
 *  C++ user code
 *       │
 *       ▼
 *  QObject (this header — thin wrapper, fully virtual vtable)
 *       │
 *       ▼  FFI calls
 *  qt-object (Rust — owns the relationship graph)
 * ```
 *
 * Rust owns the authoritative parent-child graph.  C++ owns the actual
 * QObject instances (stack or heap).  The C++ destructor orchestrates
 * the destruction sequence through FFI functions.
 *
 * ## Thread model
 *
 * QObject records the creating thread's ID.  Thread-affinity checks
 * are performed during setParent.  Full QThread integration (moveToThread,
 * thread() returning QThread*) is **not** implemented.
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
     * The constructor:
     * 1. Calls the C++ QObjectData constructor.
     * 2. Registers this object with the Rust registry.
     * 3. Sets up the parent-child relationship via FFI.
     */
    explicit QObject(QObject *parent = nullptr);

    /**
     * Virtual destructor.
     *
     * Destruction protocol:
     * 1. Notify Rust that destruction is starting (mark destructing,
     *    get child count).
     * 2. Iterate through children: take next child, delete it.
     *    Each child's destructor calls qobject_unregister_child.
     * 3. Unregister self from Rust.
     * 4. Destroy QObjectData.
     */
    virtual ~QObject();

    /// Get the parent QObject.
    QObject *parent() const noexcept;

    /// Set the parent QObject.
    ///
    /// @param parent  New parent, or nullptr.
    /// @return 0 on success, error code on failure.
    ///
    /// Error codes (QFfiStatus from qt-ffi):
    ///   1 - QObjectInvalidHandle
    ///   2 - QObjectInvalidParent
    ///   3 - QObjectCycleDetected
    ///   4 - QObjectThreadViolation
    int setParent(QObject *parent);

    /**
     * Get the number of children.
     *
     * @return Number of child QObject pointers (C++-side count).
     */
    int childrenCount() const;

protected:
    /**
     * Protected constructor for derived classes.
     *
     * This constructor is used internally by the QObjectData
     * construction sequence.  User code should use the public
     * constructor.
     */
    QObject(QObjectData &dd, QObject *parent = nullptr);

    /// Pointer to the internal data.
    QObjectData *d_ptr;

private:
    /// Internal helper for setting parent (used by constructor).
    void setParentInternal(QObject *parent);
};

// ---------------------------------------------------------------------------
// QObjectData friend declaration — QObject accesses d_ptr
// ---------------------------------------------------------------------------

// QObjectData is a friend of QObject so that derived classes can
// construct themselves using the protected constructor.

#endif // QTRUST_QT_CORE_QOBJECT_H
