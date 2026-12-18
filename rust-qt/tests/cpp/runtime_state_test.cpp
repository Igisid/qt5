// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0

#include "runtime_state_peer.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

int failures = 0;

void check(bool condition, const char *message)
{
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}

} // namespace

int main()
{
    const int count_before = qmt_custom_type_count();

    const int main_id = qRegisterMetaType<RuntimeStatePayload>("RuntimeStatePayload");
    const int count_after_main = qmt_custom_type_count();
    const int peer_id = runtime_state_probe::register_payload();
    const int peer_count = runtime_state_probe::custom_type_count();

    check(main_id > 0, "main translation unit registers custom type");
    check(peer_id == main_id, "both translation units observe the same custom type id");
    check(count_after_main == count_before + 1,
          "custom type registration increments the shared registry exactly once");
    check(peer_count == count_after_main,
          "duplicate registration in another translation unit reuses the registry entry");
    check(runtime_state_probe::payload_type_id() == main_id,
          "QMetaType::fromType resolves to the shared registry id");
    check(qmt_from_name("RuntimeStatePayload") == main_id,
          "registry name lookup resolves to the shared id");
    check(QMetaType(main_id).isValid() && QMetaType(main_id).isRegistered(),
          "registered custom type is valid and registered");
    check(std::strcmp(QMetaType(main_id).name(), "RuntimeStatePayload") == 0,
          "registered custom type name is stable");
    check(QMetaType::fromType<RuntimeStatePayload>().id() == main_id,
          "QMetaType::fromType<RuntimeStatePayload> uses the same registry entry");

    QVariant main_variant = QVariant::fromValue(RuntimeStatePayload{42});
    QVariant peer_variant = runtime_state_probe::peer_variant(42);
    check(main_variant.typeId() == main_id, "main QVariant carries the shared custom id");
    check(peer_variant.typeId() == main_id, "peer QVariant carries the shared custom id");
    check(main_variant == peer_variant, "QVariant equality works across translation units");
    check(!(main_variant != peer_variant), "QVariant inequality matches equality");
    check(main_variant.value<RuntimeStatePayload>().value == 42,
          "main QVariant payload round-trips");
    check(peer_variant.value<RuntimeStatePayload>().value == 42,
          "peer QVariant payload round-trips");

    QString main_string("main");
    QString peer_string = runtime_state_probe::peer_string("peer");
    main_string.append(peer_string);
    check(main_string == QString("mainpeer-peer"), "QString values work across translation units");
    check(main_string.size() == 13, "QString size matches constructed value");
    check(QString("alpha") == QString("alpha"), "QString equality is stable");
    check(QString("alpha") != QString("beta"), "QString inequality is stable");

    constexpr int kIterations = 500;
    bool loop_ok = true;
    for (int i = 0; i < kIterations && loop_ok; ++i) {
        QVariant variant = QVariant::fromValue(RuntimeStatePayload{i});
        loop_ok = loop_ok && variant.isValid()
                && variant.typeId() == main_id
                && variant.value<RuntimeStatePayload>().value == i;

        QString text("cycle");
        text.append(QString("-"));
        text.append(QString("x"));
        loop_ok = loop_ok && text.size() == 7
                && text == QString("cycle-x");
    }
    check(loop_ok, "repeated QVariant/QString creation and destruction succeeds");
    check(runtime_state_probe::peer_roundtrip(kIterations),
          "peer translation unit repeated object creation succeeds");

    check(qmt_custom_type_count() == peer_count,
          "custom registry count is stable after object creation/destruction");

    if (failures != 0) {
        std::fprintf(stderr, "runtime_state_test: %d check(s) failed\n", failures);
        return 1;
    }

    std::printf("runtime_state_test: shared registry state verified across 2 TUs "
                "(type id=%d, custom count=%d, iterations=%d)\n",
                main_id, peer_count, kIterations);
    return 0;
}
