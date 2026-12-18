// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// QDate / QTime / QDateTime reference checks.  Named time zones are NOT
// demonstrated: they are not implemented.

#include "../test_utils.h"

#include <QtCore/QDate.h>
#include <QtCore/QDateTime.h>
#include <QtCore/QTime.h>

void runDateTimeTests(TestRunner &runner)
{
    // QDate construction and calendar arithmetic.
    QDate leapDay(2024, 2, 29);
    CHECK(runner, "leap day is valid", leapDay.isValid());
    CHECK(runner, "leap day fields",
          leapDay.year() == 2024 && leapDay.month() == 2 && leapDay.day() == 29);
    CHECK(runner, "weekday of 2024-12-16 is Monday",
          QDate(2024, 12, 16).dayOfWeek() == 1);
    CHECK(runner, "day of year counts leap day",
          QDate(2024, 12, 31).dayOfYear() == 366);
    CHECK(runner, "days in month", QDate(2023, 2, 1).daysInMonth() == 28);
    CHECK(runner, "days in leap year", QDate(2024, 1, 1).daysInYear() == 366);
    CHECK(runner, "leap year rules",
          QDate::isLeapYear(2000) && !QDate::isLeapYear(1900));
    CHECK(runner, "invalid date rejected", !QDate::isValid(2023, 2, 29));
    CHECK(runner, "addDays crosses month boundary",
          leapDay.addDays(1) == QDate(2024, 3, 1));
    CHECK(runner, "addMonths clamps to last valid day",
          QDate(2024, 1, 31).addMonths(1) == QDate(2024, 2, 29));
    CHECK(runner, "addYears clamps leap day",
          leapDay.addYears(1) == QDate(2025, 2, 28));
    CHECK(runner, "daysTo", QDate(2024, 1, 1).daysTo(QDate(2025, 1, 1)) == 366);
    CHECK(runner, "Julian day round trip",
          QDate::fromJulianDay(leapDay.toJulianDay()) == leapDay);
    CHECK(runner, "date comparison", QDate(2024, 1, 1) < QDate(2024, 1, 2));

    // QTime construction and arithmetic (times wrap around at midnight).
    QTime time(12, 34, 56, 789);
    CHECK(runner, "time is valid", time.isValid());
    CHECK(runner, "time fields",
          time.hour() == 12 && time.minute() == 34 && time.second() == 56
              && time.msec() == 789);
    CHECK(runner, "milliseconds since start of day",
          QTime(0, 0, 0, 0).msecsSinceStartOfDay() == 0);
    CHECK(runner, "fromMSecsSinceStartOfDay",
          QTime::fromMSecsSinceStartOfDay(3661001).hour() == 1);
    CHECK(runner, "invalid time rejected", !QTime(24, 0, 0, 0).isValid());
    CHECK(runner, "addMSecs wraps past midnight",
          QTime(23, 59, 59, 900).addMSecs(200) == QTime(0, 0, 0, 100));
    CHECK(runner, "addSecs wraps before midnight",
          QTime(0, 0, 0, 100).addSecs(-1) == QTime(23, 59, 59, 100));
    CHECK(runner, "msecsTo",
          QTime(10, 0, 0, 0).msecsTo(QTime(11, 0, 0, 0)) == 3600000);
    CHECK(runner, "secsTo",
          QTime(10, 0, 0, 0).secsTo(QTime(11, 0, 30, 0)) == 3630);

    // QDateTime in UTC and at a fixed offset from UTC (no named zones).
    QDateTime epoch = QDateTime::fromMSecsSinceEpoch(0, Qt::UTC);
    CHECK(runner, "epoch is valid", epoch.isValid());
    CHECK(runner, "epoch date", epoch.date() == QDate(1970, 1, 1));
    CHECK(runner, "epoch time", epoch.time() == QTime(0, 0, 0, 0));
    CHECK(runner, "epoch toMSecsSinceEpoch", epoch.toMSecsSinceEpoch() == 0);
    CHECK(runner, "epoch toSecsSinceEpoch", epoch.toSecsSinceEpoch() == 0);
    CHECK(runner, "epoch time spec is UTC", epoch.timeSpec() == Qt::UTC);

    QDateTime utc(leapDay, QTime(23, 59, 59, 500), Qt::UTC);
    CHECK(runner, "UTC datetime is valid", utc.isValid());
    CHECK(runner, "addMSecs rolls into the next day",
          utc.addMSecs(600).date() == QDate(2024, 3, 1));
    CHECK(runner, "addDays", utc.addDays(1).date() == QDate(2024, 3, 1));

    QDateTime offset = QDateTime::fromMSecsSinceEpoch(
        0, Qt::OffsetFromUTC, 3 * 3600);
    CHECK(runner, "fixed-offset local time",
          offset.date() == QDate(1970, 1, 1)
              && offset.time() == QTime(3, 0, 0, 0));
    CHECK(runner, "fixed-offset epoch round trip",
          offset.toMSecsSinceEpoch() == 0);
    CHECK(runner, "fixed-offset value", offset.offsetFromUtc() == 10800);
    CHECK(runner, "fixed-offset toUTC",
          offset.toUTC().time() == QTime(0, 0, 0, 0));

    QDateTime preEpoch =
        QDateTime::fromMSecsSinceEpoch(-2208988800000LL, Qt::UTC);
    CHECK(runner, "negative epoch is 1900-01-01",
          preEpoch.date() == QDate(1900, 1, 1));

    QDateTime invalid(QDate(2023, 2, 29), QTime(0, 0, 0, 0), Qt::UTC);
    CHECK(runner, "invalid datetime is reported invalid", !invalid.isValid());
    CHECK(runner, "invalid datetime epoch is zero",
          invalid.toMSecsSinceEpoch() == 0);

    SKIP(runner, "named time zones (Qt::TimeZone)",
         "named time zone support is not implemented; only UTC, LocalTime "
         "and fixed OffsetFromUTC values are demonstrated");
}
