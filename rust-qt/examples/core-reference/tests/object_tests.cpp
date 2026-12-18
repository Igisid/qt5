// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// QObject reference checks limited to the implemented lifecycle subset:
// construction, destruction, parent-child ownership and objectName (absent).
// Signals/slots, meta-object, properties and events are NOT demonstrated.

#include "../test_utils.h"

#include <QtCore/QObject.h>

static int g_destructions = 0;

class CountedObject : public QObject {
public:
    explicit CountedObject(QObject *parent = nullptr) : QObject(parent) {}
    ~CountedObject() override { ++g_destructions; }
};

void runObjectTests(TestRunner &runner)
{
    g_destructions = 0;

    // Construction with and without a parent.
    {
        CountedObject root;
        CHECK(runner, "object without parent", root.parent() == nullptr);
        CHECK(runner, "new object has no children", root.childrenCount() == 0);

        CountedObject child(&root);
        CHECK(runner, "child records its parent", child.parent() == &root);
        CHECK(runner, "parent tracks one child", root.childrenCount() == 1);
    }
    CHECK(runner, "stack objects are destroyed", g_destructions == 2);

    // Destroying a parent destroys all of its children.
    g_destructions = 0;
    {
        CountedObject *parent = new CountedObject();
        new CountedObject(parent);
        new CountedObject(parent);
        CHECK(runner, "parent tracks two heap children",
              parent->childrenCount() == 2);
        delete parent;
    }
    CHECK(runner, "parent deletion cascades to children", g_destructions == 3);

    // A child deleted first removes itself from its parent.
    g_destructions = 0;
    {
        CountedObject parent;
        CountedObject *child = new CountedObject(&parent);
        CHECK(runner, "child registered before deletion",
              parent.childrenCount() == 1);
        delete child;
        CHECK(runner, "child deletion is observable", g_destructions == 1);
        CHECK(runner, "parent no longer tracks deleted child",
              parent.childrenCount() == 0);
    }
    CHECK(runner, "remaining parent is destroyed", g_destructions == 2);

    // Reparenting and cyclic-relationship rejection.
    g_destructions = 0;
    {
        CountedObject first;
        CountedObject second;
        CountedObject child(&first);
        CHECK(runner, "reparenting succeeds", child.setParent(&second) == 0);
        CHECK(runner, "child parent changed",
              child.parent() == &second && first.childrenCount() == 0
                  && second.childrenCount() == 1);
        // Making the former parent a child of its own child is a cycle.
        CHECK(runner, "cycle is rejected", second.setParent(&child) != 0);
    }
    CHECK(runner, "all objects in reparenting scope destroyed",
          g_destructions == 3);

    SKIP(runner, "QObject::objectName()",
         "objectName is not implemented in the current QObject subset");
}
