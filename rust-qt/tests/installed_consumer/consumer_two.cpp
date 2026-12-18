// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0

#include "consumer_shared.hpp"

#include <cstdio>

int main()
{
    const int id = qRegisterMetaType<InstalledConsumerPayload>("InstalledConsumerPayload");
    const int result = installed_consumer_probe::run_checks("consumer_two", id);
    if (result <= 0)
        return 1;

    QVariant number(2026);
    if (!number.isValid() || number.typeId() != QMetaType::Int)
        return 1;

    QByteArray bytes("hello");
    bytes.append(" world");
    if (bytes.size() != 11 || bytes != QByteArray("hello world"))
        return 1;

    const QDate date(2026, 12, 17);
    if (!date.isValid() || date.year() != 2026 || date.month() != 12 || date.day() != 17)
        return 1;

    const QTime time(12, 34, 56);
    if (!time.isValid() || time.hour() != 12 || time.minute() != 34 || time.second() != 56)
        return 1;

    const QDateTime dateTime(date, time, Qt::UTC);
    if (!dateTime.isValid() || dateTime.date() != date || dateTime.time() != time
        || dateTime.timeSpec() != Qt::UTC) {
        return 1;
    }

    QObject root;
    QObject child(&root);
    if (child.parent() != &root)
        return 1;

    std::printf("consumer_two: installed consumer checks passed (type id=%d)\n", result);
    return 0;
}
