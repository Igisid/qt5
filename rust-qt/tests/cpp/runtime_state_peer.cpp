// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0

#include "runtime_state_peer.h"

namespace runtime_state_probe {

int register_payload()
{
    return qRegisterMetaType<RuntimeStatePayload>("RuntimeStatePayload");
}

int payload_type_id()
{
    return qMetaTypeId<RuntimeStatePayload>();
}

int custom_type_count()
{
    return qmt_custom_type_count();
}

RuntimeStatePayload peer_payload(int value)
{
    return RuntimeStatePayload{value};
}

QVariant peer_variant(int value)
{
    const RuntimeStatePayload payload = peer_payload(value);
    return QVariant::fromValue(payload);
}

QString peer_string(const char *text)
{
    QString result(text);
    const unsigned short suffix[] = {'-', 'p', 'e', 'e', 'r'};
    result.append(QString(suffix, 5));
    return result;
}

bool peer_roundtrip(int iterations)
{
    for (int i = 0; i < iterations; ++i) {
        const RuntimeStatePayload payload{1000 + i};
        QVariant variant = QVariant::fromValue(payload);
        if (!variant.isValid() || variant.typeId() != payload_type_id())
            return false;
        if (variant.value<RuntimeStatePayload>().value != payload.value)
            return false;

        QString text = peer_string("peer");
        if (text.size() != 9)
            return false;
        text.append(QString("-tail"));
        if (text != QString("peer-peer-tail"))
            return false;
    }
    return true;
}

} // namespace runtime_state_probe
