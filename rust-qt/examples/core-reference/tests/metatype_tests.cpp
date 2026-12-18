// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// QMetaType reference checks: built-in lookup, custom type registration and
// value construction/destruction through the global registry.

#include "../test_utils.h"

#include <QtCore/QMetaType/QMetaType.h>
#include <QtCore/QMetaType/QMetaTypeId.h>

#include <cstring>

struct ReferencePoint {
    int x;
    int y;

    bool operator==(const ReferencePoint &other) const
    {
        return x == other.x && y == other.y;
    }
};

Q_DECLARE_METATYPE_CUSTOM(ReferencePoint)

void runMetaTypeTests(TestRunner &runner)
{
    // Built-in type lookup by id and by name.
    QMetaType intType(QMetaType::Int);
    CHECK(runner, "built-in int is registered", intType.isRegistered());
    CHECK(runner, "built-in int id", intType.id() == 2);
    CHECK(runner, "built-in int name",
          intType.name() != nullptr && std::strcmp(intType.name(), "int") == 0);
    CHECK(runner, "built-in int size",
          intType.sizeOf() == static_cast<qsizetype>(sizeof(int)));
    CHECK(runner, "built-in int alignment",
          intType.alignOf() == static_cast<qsizetype>(alignof(int)));
    CHECK(runner, "fromType<int> matches the built-in id",
          QMetaType::fromType<int>().id() == QMetaType::Int);
    CHECK(runner, "fromName(\"int\") finds the built-in id",
          QMetaType::fromName("int").id() == QMetaType::Int);

    QMetaType doubleType = QMetaType::fromType<double>();
    CHECK(runner, "built-in double id", doubleType.id() == QMetaType::Double);
    CHECK(runner, "built-in double size",
          doubleType.sizeOf() == static_cast<qsizetype>(sizeof(double)));

    QMetaType unknown;
    CHECK(runner, "unknown type is not registered", !unknown.isValid());
    CHECK(runner, "unknown type has no name", unknown.name() == nullptr);
    CHECK(runner, "unknown type has size zero", unknown.sizeOf() == 0);

    // Registration of a custom C++ type.
    const int customId = qRegisterMetaType<ReferencePoint>("ReferencePoint");
    CHECK(runner, "custom type gets a user id", customId >= QMetaType::User);
    QMetaType customType(customId);
    CHECK(runner, "custom type is registered", customType.isRegistered());
    CHECK(runner, "custom type name",
          customType.name() != nullptr
              && std::strcmp(customType.name(), "ReferencePoint") == 0);
    CHECK(runner, "custom type size",
          customType.sizeOf() == static_cast<qsizetype>(sizeof(ReferencePoint)));
    CHECK(runner, "custom type alignment",
          customType.alignOf() == static_cast<qsizetype>(alignof(ReferencePoint)));
    CHECK(runner, "custom type is default constructible",
          customType.isDefaultConstructible());
    CHECK(runner, "custom type is copy constructible",
          customType.isCopyConstructible());
    CHECK(runner, "custom type is equality comparable",
          customType.isEqualityComparable());
    CHECK(runner, "repeated registration is idempotent",
          qRegisterMetaType<ReferencePoint>("ReferencePoint") == customId);

    // Type construction and destruction.
    void *defaultValue = customType.create();
    CHECK(runner, "create() returns storage", defaultValue != nullptr);
    if (defaultValue) {
        auto *point = static_cast<ReferencePoint *>(defaultValue);
        CHECK(runner, "created value is default constructed",
              point->x == 0 && point->y == 0);
        point->x = 3;
        point->y = 4;
        customType.destroy(defaultValue);
    }

    ReferencePoint source{ 3, 4 };
    void *copy = customType.create(&source);
    CHECK(runner, "create(copy) returns storage", copy != nullptr);
    if (copy) {
        CHECK(runner, "create(copy) copies the value",
              *static_cast<ReferencePoint *>(copy) == source);
        CHECK(runner, "equals compares registered values",
              customType.equals(copy, &source));
        static_cast<ReferencePoint *>(copy)->x = 9;
        CHECK(runner, "mutating the copy does not affect the source",
              source.x == 3 && !customType.equals(copy, &source));
        customType.destroy(copy);
    }
}
