// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0

#include "consumer_shared.hpp"

namespace installed_consumer_probe {

int register_payload()
{
    return qRegisterMetaType<InstalledConsumerPayload>("InstalledConsumerPayload");
}

int payload_type_id()
{
    return qMetaTypeId<InstalledConsumerPayload>();
}

int custom_type_count()
{
    return qmt_custom_type_count();
}

QVariant make_peer_variant(int value)
{
    const InstalledConsumerPayload payload{value};
    return QVariant::fromValue(payload);
}

QString make_peer_text(const char *text)
{
    QString result(text);
    result.append(QString("-peer"));
    return result;
}

bool peer_exercise(int iterations)
{
    for (int i = 0; i < iterations; ++i) {
        const InstalledConsumerPayload payload{100 + i};
        QVariant variant = QVariant::fromValue(payload);
        if (!variant.isValid() || variant.typeId() != payload_type_id())
            return false;
        if (variant.value<InstalledConsumerPayload>().value != payload.value)
            return false;

        QString text = make_peer_text("installed");
        if (text != QString("installed-peer"))
            return false;
    }
    return true;
}

} // namespace installed_consumer_probe
