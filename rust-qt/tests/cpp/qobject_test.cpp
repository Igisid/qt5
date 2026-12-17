#include "QtCore/QObject.h"

// Keep assertions active even in Release builds: qobject_test relies on
// <cassert>, and CMake Release builds otherwise define NDEBUG.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>

// ---------------------------------------------------------------------------
// TestObject — records destructor invocation
// ---------------------------------------------------------------------------

static int g_destruction_count = 0;

class TestObject : public QObject {
public:
    explicit TestObject(QObject *parent = nullptr)
        : QObject(parent) {}

    ~TestObject() override {
        ++g_destruction_count;
    }
};

static void reset_counter() {
    g_destruction_count = 0;
}

static void pass(const char *name) {
    printf("  PASS: %s\n", name);
}

// ---------------------------------------------------------------------------
// Test: basic construction
// ---------------------------------------------------------------------------

static void test_construction() {
    printf("test_construction: ");
    reset_counter();

    {
        TestObject *obj = new TestObject(nullptr);
        assert(obj->parent() == nullptr);
        delete obj;
    }
    assert(g_destruction_count == 1);

    {
        TestObject *parent = new TestObject(nullptr);
        TestObject *child = new TestObject(parent);
        assert(child->parent() == parent);
        delete child;
        delete parent;
    }
    assert(g_destruction_count == 3);

    pass("construction");
}

// ---------------------------------------------------------------------------
// Test: parent destruction deletes children
// ---------------------------------------------------------------------------

static void test_parent_destruction() {
    printf("test_parent_destruction: ");
    reset_counter();

    {
        TestObject *parent = new TestObject(nullptr);
        TestObject *child1 = new TestObject(parent);
        TestObject *child2 = new TestObject(parent);
        TestObject *child3 = new TestObject(parent);

        delete parent;
    }
    assert(g_destruction_count == 4);

    pass("parent_destruction");
}

// ---------------------------------------------------------------------------
// Test: child destruction before parent
// ---------------------------------------------------------------------------

static void test_child_before_parent() {
    printf("test_child_before_parent: ");
    reset_counter();

    {
        TestObject *parent = new TestObject(nullptr);
        TestObject *child1 = new TestObject(parent);
        TestObject *child2 = new TestObject(parent);

        delete child1;
        assert(g_destruction_count == 1);

        delete child2;
        assert(g_destruction_count == 2);

        delete parent;
    }
    assert(g_destruction_count == 3);

    pass("child_before_parent");
}

// ---------------------------------------------------------------------------
// Test: reparenting
// ---------------------------------------------------------------------------

static void test_reparenting() {
    printf("test_reparenting: ");
    reset_counter();

    {
        TestObject *parentA = new TestObject(nullptr);
        TestObject *parentB = new TestObject(nullptr);
        TestObject *child = new TestObject(parentA);

        assert(child->parent() == parentA);

        int err = child->setParent(parentB);
        assert(err == 0);
        assert(child->parent() == parentB);

        delete child;
        delete parentA;
        delete parentB;
    }
    assert(g_destruction_count == 3);

    pass("reparenting");
}

// ---------------------------------------------------------------------------
// Test: multi-level ownership
// ---------------------------------------------------------------------------

static void test_multi_level() {
    printf("test_multi_level: ");
    reset_counter();

    {
        TestObject *a = new TestObject(nullptr);
        TestObject *b = new TestObject(a);
        TestObject *c = new TestObject(b);
        TestObject *d = new TestObject(c);

        assert(d->parent() == c);
        assert(c->parent() == b);
        assert(b->parent() == a);

        delete a;
    }
    assert(g_destruction_count == 4);

    pass("multi_level");
}

// ---------------------------------------------------------------------------
// Test: cyclic relationship rejection
// ---------------------------------------------------------------------------

static void test_cycle_rejection() {
    printf("test_cycle_rejection: ");
    reset_counter();

    {
        TestObject *a = new TestObject(nullptr);
        TestObject *b = new TestObject(a);

        // Same parent is no-op.
        int err = b->setParent(a);
        assert(err == 0);

        // a->parent = b would create cycle (b is child of a).
        // Rust should reject.
        err = a->setParent(b);
        assert(err != 0);

        delete b;
        delete a;
    }

    pass("cycle_rejection");
}

// ---------------------------------------------------------------------------
// Test: virtual destructor
// ---------------------------------------------------------------------------

static void test_virtual_destructor() {
    printf("test_virtual_destructor: ");
    reset_counter();

    {
        QObject *parent = new QObject(nullptr);
        QObject *child = new TestObject(parent);

        delete child;
        assert(g_destruction_count == 1);

        delete parent;
    }

    pass("virtual_destructor");
}

// ---------------------------------------------------------------------------
// Test: independent child destruction + parent cascade
// ---------------------------------------------------------------------------

static void test_mixed_lifecycle() {
    printf("test_mixed_lifecycle: ");
    reset_counter();

    {
        TestObject *root = new TestObject(nullptr);
        TestObject *child1 = new TestObject(root);
        TestObject *child2 = new TestObject(root);
        TestObject *grandchild = new TestObject(child1);

        delete grandchild;
        assert(g_destruction_count == 1);

        delete child1;
        assert(g_destruction_count == 2);

        delete child2;
        assert(g_destruction_count == 3);

        delete root;
    }
    assert(g_destruction_count == 4);

    pass("mixed_lifecycle");
}

// ---------------------------------------------------------------------------
// Main
// ---------------------------------------------------------------------------

int main() {
    printf("Running QObject lifecycle tests...\n\n");

    test_construction();
    test_parent_destruction();
    test_child_before_parent();
    test_reparenting();
    test_multi_level();
    test_cycle_rejection();
    test_virtual_destructor();
    test_mixed_lifecycle();

    printf("\nAll tests passed.\n");
    return 0;
}
