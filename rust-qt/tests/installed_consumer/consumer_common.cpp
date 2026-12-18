// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0

#include "consumer_shared.hpp"

#include <cstdio>
#include <cstring>
#include <string>

namespace installed_consumer_probe {

int run_checks(const char *label, int expected_id)
{
    const int count_before_common = custom_type_count();
    const int common_id = qRegisterMetaType<InstalledConsumerPayload>("InstalledConsumerPayload");
    const int peer_id = register_payload();
    const int count_after = custom_type_count();

    if (expected_id <= 0 || common_id != expected_id || peer_id != expected_id) {
        std::fprintf(stderr, "%s: registry id mismatch (main=%d common=%d peer=%d)\n",
                     label, expected_id, common_id, peer_id);
        return -1;
    }
    if (count_before_common != 1 || count_after != 1) {
        std::fprintf(stderr, "%s: custom type count mismatch (before=%d after=%d)\n",
                     label, count_before_common, count_after);
        return -1;
    }
    if (payload_type_id() != expected_id
        || QMetaType::fromType<InstalledConsumerPayload>().id() != expected_id
        || qmt_from_name("InstalledConsumerPayload") != expected_id) {
        std::fprintf(stderr, "%s: registry lookup mismatch\n", label);
        return -1;
    }

    const QMetaType meta(expected_id);
    if (!meta.isValid() || !meta.isRegistered()
        || std::strcmp(meta.name(), "InstalledConsumerPayload") != 0) {
        std::fprintf(stderr, "%s: QMetaType metadata mismatch\n", label);
        return -1;
    }

    QVariant local_variant = QVariant::fromValue(InstalledConsumerPayload{77});
    QVariant peer_variant = make_peer_variant(77);
    if (local_variant.typeId() != expected_id || peer_variant.typeId() != expected_id) {
        std::fprintf(stderr, "%s: QVariant type id mismatch\n", label);
        return -1;
    }
    if (!(local_variant == peer_variant)
        || local_variant.value<InstalledConsumerPayload>().value != 77) {
        std::fprintf(stderr, "%s: QVariant value mismatch\n", label);
        return -1;
    }

    QString text("installed");
    const QString peer_text = make_peer_text("installed");
    text.append(QString(":ok"));
    if (text != QString("installed:ok") || peer_text != QString("installed-peer")) {
        std::fprintf(stderr, "%s: QString mismatch\n", label);
        return -1;
    }

    constexpr int kIterations = 300;
    bool objects_ok = true;
    for (int i = 0; i < kIterations && objects_ok; ++i) {
        QVariant variant = QVariant::fromValue(InstalledConsumerPayload{i});
        objects_ok = variant.isValid()
                && variant.typeId() == expected_id
                && variant.value<InstalledConsumerPayload>().value == i;

        QString loop_text("value-");
        loop_text.append(QString("loop"));
        objects_ok = objects_ok && loop_text.size() == 10
                && loop_text == QString("value-loop");
    }
    if (!objects_ok || !peer_exercise(kIterations)) {
        std::fprintf(stderr, "%s: repeated object exercise failed\n", label);
        return -1;
    }
    if (custom_type_count() != 1) {
        std::fprintf(stderr, "%s: registry count changed after object exercise\n", label);
        return -1;
    }

    return expected_id;
}

} // namespace installed_consumer_probe
