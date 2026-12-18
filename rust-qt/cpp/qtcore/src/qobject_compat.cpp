#include "QtCore/QObject.h"
#include <cstdint>
#include <new>

// ---------------------------------------------------------------------------
// C++ QObject implementation
// ---------------------------------------------------------------------------

/**
 * Thread-local flag to prevent double-registration.
 * Used when a derived class constructor calls the QObject base constructor
 * which already registers the object.
 */
static thread_local bool g_registration_guard = false;

/**
 * Register this QObject in the Rust registry.
 *
 * The flow for `new TestObject(parent)` is:
 * 1. `TestObject(parent)` calls `QObject(parent)`
 * 2. `QObject(parent)` sets `d_ptr`, then calls `qobject_register()`
 * 3. `qobject_register()` inserts `this` into Rust registry
 * 4. If `parent != nullptr`, it looks up the parent in Rust and sets the relationship
 *
 * For the parent object (already created), it was registered in step 1 of
 * the parent's own construction, so `find_by_ptr(parent)` succeeds.
 */
static void qobject_register_impl(QObject *obj, QObject *parent) {
    if (g_registration_guard) return;
    g_registration_guard = true;

    qobject_register(
        reinterpret_cast<std::uintptr_t>(obj),
        reinterpret_cast<std::uintptr_t>(parent));

    g_registration_guard = false;
}

QObject::QObject(QObject *parent)
    : d_ptr(nullptr)
{
    // Allocate and initialize QObjectData.
    d_ptr = new QObjectData();
    d_ptr->q_ptr = this;
    d_ptr->parent = parent;

    // Register in Rust AFTER the object is fully constructed.
    // This ensures the Rust registry has an entry for `this` before
    // any child tries to look it up.
    qobject_register_impl(this, parent);
}

QObject::QObject(QObjectData &dd, QObject *parent)
    : d_ptr(&dd)
{
    d_ptr->q_ptr = this;
    if (parent) {
        d_ptr->parent = parent;
        // Register derived object in Rust.
        qobject_register_impl(this, parent);
    }
}

QObject::~QObject()
{
    if (!d_ptr)
        return;

    // Step 1: Notify Rust and get child count.
    int child_count = qobject_begin_destroy(
        reinterpret_cast<std::uintptr_t>(this));

    // Step 2: Delete all children recursively.
    // Each child's destructor will call qobject_unregister_child.
    for (int i = 0; i < child_count; ++i) {
        std::uintptr_t raw = qobject_take_next_child(
            reinterpret_cast<std::uintptr_t>(this));
        if (raw == 0)
            break;
        delete reinterpret_cast<QObject *>(raw);
    }

    // Step 3: Unregister self from Rust.
    qobject_unregister_child(
        reinterpret_cast<std::uintptr_t>(this));

    // Step 4: Destroy QObjectData.
    delete d_ptr;
    d_ptr = nullptr;
}

QObject *QObject::parent() const noexcept
{
    return d_ptr ? d_ptr->parent : nullptr;
}

int QObject::setParent(QObject *parent)
{
    if (!d_ptr) return 1;
    if (parent == this) return 3; // QObjectCycleDetected
    d_ptr->parent = parent;
    return qobject_set_parent(
        reinterpret_cast<std::uintptr_t>(this),
        reinterpret_cast<std::uintptr_t>(parent));
}

void QObject::setParentInternal(QObject *parent)
{
    if (!parent || parent == this) return;
    d_ptr->parent = parent;
}

int QObject::childrenCount() const
{
    if (!d_ptr) return 0;
    return qobject_child_count(
        reinterpret_cast<std::uintptr_t>(const_cast<QObject *>(this)));
}
