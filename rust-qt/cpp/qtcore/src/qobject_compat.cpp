#include "QtCore/QObject.h"

#include <qt-ffi/QFfiStatus.h>

// ---------------------------------------------------------------------------
// Rust -> C++ allocation hook used by qobject_new().
//
// The Rust qobject_ffi::qobject_new entry point calls back into C++ to allocate
// the actual QObject instance.  This symbol is deliberately internal (hidden
// visibility; not part of the public header contract).
// ---------------------------------------------------------------------------
extern "C" void *qobject_cpp_new(void *parent)
{
    return new QObject(static_cast<QObject *>(parent));
}

// ---------------------------------------------------------------------------
// QObject implementation
// ---------------------------------------------------------------------------

/**
 * Construct a QObject with an optional parent.
 *
 * This constructor:
 * 1. Allocates QObjectData on the heap.
 * 2. Sets d_ptr->q_ptr to `this`.
 * 3. Calls setParentInternal(parent) to register with Rust.
 */
QObject::QObject(QObject *parent)
    : d_ptr(new QObjectData())
{
    d_ptr->q_ptr = this;
    setParentInternal(parent);
}

/**
 * Protected constructor for derived classes.
 *
 * @param dd  Reference to a pre-allocated QObjectData.
 * @param parent  Parent QObject, or nullptr.
 *
 * @note This constructor is for internal / advanced use only.
 *       Derived classes should use the public constructor path.
 */
QObject::QObject(QObjectData &dd, QObject *parent)
    : d_ptr(&dd)
{
    d_ptr->q_ptr = this;
    if (parent) {
        setParentInternal(parent);
    }
}

/**
 * Virtual destructor.
 *
 * Destruction protocol (orchestrated by the C++ destructor):
 *
 * 1. Notify Rust that destruction is starting:
 *    `qobject_begin_destroy(this)` — marks the object as destructing
 *    in the Rust registry and returns the number of children.
 *
 * 2. Iterate through children:
 *    For each child, call `qobject_take_next_child(this)` to get the
 *    child's C++ pointer, then `delete` it.  The child's destructor
 *    will call `qobject_unregister_child(child_ptr)` to remove itself
 *    from the Rust registry.
 *
 * 3. After all children are deleted, the destructor returns.
 *    The object's memory is deallocated naturally by the C++ runtime.
 *
 * 4. `qobject_unregister_child(this)` is called at the very end to
 *    clean up the Rust registry entry.
 */
QObject::~QObject()
{
    if (!d_ptr)
        return;

    // Step 1: Mark as destructing and get child count.
    int child_count = qobject_begin_destroy(this);

    // Step 2: Delete all remaining children.
    while (child_count > 0) {
        void *child_ptr = qobject_take_next_child(this);
        if (!child_ptr)
            break;
        // Delete the child. This invokes QObject::~QObject(), which
        // recursively deletes the child's children and unregisters.
        delete static_cast<QObject *>(child_ptr);
        --child_count;
    }

    // Step 3: Unregister self from Rust.
    // At this point, all children have been deleted and removed from
    // their parents' lists in the Rust registry.
    qobject_unregister_child(this);

    // Step 4: Destroy QObjectData.
    delete d_ptr;
    d_ptr = nullptr;
}

/**
 * Get the parent QObject.
 */
QObject *QObject::parent() const noexcept
{
    return d_ptr ? d_ptr->parent : nullptr;
}

/**
 * Set the parent QObject.
 *
 * Updates both the C++ side (d_ptr->parent) and the Rust registry.
 */
int QObject::setParent(QObject *parent)
{
    if (!d_ptr)
        return static_cast<int>(QFfiStatus::QObjectInvalidHandle);

    // Prevent self-parenting (early C++ check).
    if (parent == this)
        return static_cast<int>(QFfiStatus::QObjectCycleDetected);

    // Update C++ side.
    d_ptr->parent = parent;

    // Update Rust registry.
    return qobject_set_parent(this, parent);
}

/**
 * Internal setParent used by the constructor.
 *
 * This is called during construction.  At this point the Rust registry
 * does NOT yet have this object (qobject_new registers it after
 * the constructor returns).  We only update the C++ side here.
 */
void QObject::setParentInternal(QObject *parent)
{
    if (!parent)
        return;

    // Prevent self-parenting (defensive check).
    if (parent == this)
        return;

    // Set parent on C++ side only.
    // The Rust registry relationship is set up by qobject_new
    // AFTER the constructor returns.
    d_ptr->parent = parent;
}

/**
 * Get the number of children (C++ side).
 *
 * @return Number of child QObject pointers.
 */
int QObject::childrenCount() const
{
    if (!d_ptr)
        return 0;
    // Delegate to Rust registry for accurate count.
    return qobject_child_count(const_cast<QObject *>(this));
}
