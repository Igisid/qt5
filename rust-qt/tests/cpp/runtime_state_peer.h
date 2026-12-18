// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// Shared declarations for the multi-translation-unit runtime-state test.

#ifndef QTRUST_RUNTIME_STATE_PEER_H
#define QTRUST_RUNTIME_STATE_PEER_H

#include <QtCore/QVariant.h>
#include <QtCore/QMetaType/QMetaType.h>
#include <QtCore/QMetaType/QMetaTypeId.h>
#include <QtCore/QString.h>

struct RuntimeStatePayload {
    int value = 0;

    bool operator==(const RuntimeStatePayload &other) const
    {
        return value == other.value;
    }
};

Q_DECLARE_METATYPE(RuntimeStatePayload)

namespace runtime_state_probe {

int register_payload();
int payload_type_id();
int custom_type_count();
RuntimeStatePayload peer_payload(int value);
QVariant peer_variant(int value);
QString peer_string(const char *text);
bool peer_roundtrip(int iterations);

} // namespace runtime_state_probe

#endif // QTRUST_RUNTIME_STATE_PEER_H
