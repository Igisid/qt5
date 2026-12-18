// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0

#ifndef QTRUST_INSTALLED_CONSUMER_SHARED_HPP
#define QTRUST_INSTALLED_CONSUMER_SHARED_HPP

#include <QtCore/QByteArray.h>
#include <QtCore/QDate.h>
#include <QtCore/QDateTime.h>
#include <QtCore/QMetaType/QMetaType.h>
#include <QtCore/QMetaType/QMetaTypeId.h>
#include <QtCore/QObject.h>
#include <QtCore/QString.h>
#include <QtCore/QTime.h>
#include <QtCore/QVariant.h>

#if !defined(__cplusplus) || __cplusplus < 202002L
#error "QTRust::Core requires C++20; QTRust::Core did not propagate cxx_std_20"
#endif

struct InstalledConsumerPayload {
    int value = 0;

    bool operator==(const InstalledConsumerPayload &other) const
    {
        return value == other.value;
    }
};

Q_DECLARE_METATYPE(InstalledConsumerPayload)

namespace installed_consumer_probe {

int register_payload();
int payload_type_id();
int custom_type_count();
QVariant make_peer_variant(int value);
QString make_peer_text(const char *text);
bool peer_exercise(int iterations);
int run_checks(const char *label, int expected_id);

} // namespace installed_consumer_probe

#endif // QTRUST_INSTALLED_CONSUMER_SHARED_HPP
