// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// QVariant reference checks: primitive values, string/byte-array storage,
// fromValue<T>()/value<T>(), copy/move and type inspection.

#include "../test_utils.h"

#include <QtCore/QByteArray.h>
#include <QtCore/QMetaType/QMetaType.h>
#include <QtCore/QMetaType/QMetaTypeId.h>
#include <QtCore/QString.h>
#include <QtCore/QVariant.h>

#include <cstring>
#include <utility>

struct VariantPayload {
    int number;
    bool operator==(const VariantPayload &other) const
    {
        return number == other.number;
    }
};

Q_DECLARE_METATYPE_CUSTOM(VariantPayload)

void runVariantTests(TestRunner &runner)
{
    // Invalid default state.
    QVariant invalid;
    CHECK(runner, "default QVariant is invalid", !invalid.isValid());
    CHECK(runner, "default QVariant is null", invalid.isNull());
    CHECK(runner, "default QVariant type id is zero", invalid.typeId() == 0);

    // Primitive values.
    QVariant boolean(true);
    CHECK(runner, "bool variant type id", boolean.typeId() == QMetaType::Bool);
    CHECK(runner, "bool variant value", boolean.value<bool>());

    QVariant integer(42);
    CHECK(runner, "int variant type id", integer.typeId() == QMetaType::Int);
    CHECK(runner, "int variant value", integer.value<int>() == 42);
    CHECK(runner, "int variant type name",
          integer.typeName() != nullptr
              && std::strcmp(integer.typeName(), "int") == 0);
    CHECK(runner, "int variant metaType", integer.metaType().id() == QMetaType::Int);
    CHECK(runner, "int variant is valid and non-null",
          integer.isValid() && !integer.isNull());

    QVariant floating(2.5);
    CHECK(runner, "double variant type id", floating.typeId() == QMetaType::Double);
    CHECK(runner, "double variant value", floating.value<double>() == 2.5);

    // QByteArray storage (implemented directly by a QVariant constructor).
    QVariant bytes(QByteArray("abc"));
    CHECK(runner, "QByteArray variant type id",
          bytes.typeId() == QMetaType::QByteArray);
    CHECK(runner, "QByteArray variant value",
          bytes.value<QByteArray>() == QByteArray("abc"));
    CHECK(runner, "QByteArray variant get_if",
          get_if<QByteArray>(&bytes) != nullptr);

    // QString storage requires attaching TypeOperations to built-in id 10;
    // this registration is idempotent and is done explicitly here so the
    // example is self-contained.
    const int stringId = qRegisterMetaType<QString>("QString");
    CHECK(runner, "QString registration uses built-in id",
          stringId == QMetaType::QString);
    QVariant text = QVariant::fromValue(QString("Привет"));
    CHECK(runner, "QString variant type id", text.typeId() == QMetaType::QString);
    CHECK(runner, "QString variant value",
          text.value<QString>() == QString("Привет"));

    // fromValue<T>() / value<T>() for a custom C++ type.
    QVariant payload = QVariant::fromValue(VariantPayload{ 7 });
    CHECK(runner, "custom variant is valid", payload.isValid());
    CHECK(runner, "custom variant type id >= User",
          payload.typeId() >= QMetaType::User);
    CHECK(runner, "custom variant value",
          payload.value<VariantPayload>().number == 7);
    VariantPayload *raw = get_if<VariantPayload>(&payload);
    CHECK(runner, "custom variant get_if", raw != nullptr);
    if (raw)
        CHECK(runner, "custom variant mutable access", raw->number == 7);

    // Copying is a deep copy; moving transfers ownership.
    QVariant copy = integer;
    CHECK(runner, "copy is equal", copy == integer);
    get<int>(copy) = 99;
    CHECK(runner, "copy mutation does not affect the source",
          integer.value<int>() == 42);
    CHECK(runner, "copy mutation is visible on the copy",
          copy.value<int>() == 99);

    QVariant moveTarget;
    moveTarget = std::move(copy);
    CHECK(runner, "move assignment transfers value",
          moveTarget.value<int>() == 99);
    CHECK(runner, "moved-from variant is invalid", !copy.isValid());
    CHECK(runner, "equality compares primitive values",
          QVariant(42) == QVariant(42) && QVariant(42) != QVariant(43));
}
