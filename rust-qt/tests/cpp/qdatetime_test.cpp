#include "QtCore/QDate.h"
#include "QtCore/QTime.h"
#include "QtCore/QDateTime.h"
#include <cassert>
#include <cstdio>
#include <cstdint>

static int failures = 0;
#define CHECK(name, cond) do { if (!(cond)) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; } else { std::fprintf(stderr, "OK: %s\n", name); } } while(0)

int main() {
    // QDate
    QDate d;
    CHECK("date null", d.isNull() && !d.isValid());
    QDate d1(2024, 2, 29);
    CHECK("leap day valid", d1.isValid());
    CHECK("leap day ymd", d1.year()==2024 && d1.month()==2 && d1.day()==29);
    CHECK("dayOfWeek 2024-12-16 Mon", QDate(2024,12,16).dayOfWeek()==1);
    CHECK("dayOfYear", QDate(2024,12,31).dayOfYear()==366);
    CHECK("daysInMonth", QDate(2023,2,1).daysInMonth()==28);
    CHECK("daysInYear", QDate(2024,1,1).daysInYear()==366);
    CHECK("isLeapYear static", QDate::isLeapYear(2000) && !QDate::isLeapYear(1900));
    CHECK("isValid static", QDate::isValid(2023,2,29)==false);
    CHECK("addDays", d1.addDays(1) == QDate(2024,3,1));
    CHECK("addMonths clamp", QDate(2024,1,31).addMonths(1) == QDate(2024,2,29));
    CHECK("addYears clamp", QDate(2024,2,29).addYears(1) == QDate(2025,2,28));
    CHECK("daysTo", QDate(2024,1,1).daysTo(QDate(2025,1,1)) == 366);
    CHECK("comparison", QDate(2024,1,1) < QDate(2024,1,2));
    CHECK("julian roundtrip", QDate::fromJulianDay(d1.toJulianDay()) == d1);

    // QTime
    QTime t;
    CHECK("time null", t.isNull() && !t.isValid());
    QTime t1(12, 34, 56, 789);
    CHECK("time valid", t1.isValid());
    CHECK("time parts", t1.hour()==12 && t1.minute()==34 && t1.second()==56 && t1.msec()==789);
    CHECK("msecsSinceStartOfDay", QTime(0,0,0,0).msecsSinceStartOfDay()==0);
    CHECK("fromMSecsSinceStartOfDay", QTime::fromMSecsSinceStartOfDay(3661001).hour()==1);
    CHECK("invalid time", QTime(24,0,0,0).isValid()==false);
    CHECK("addMSecs wrap", QTime(23,59,59,900).addMSecs(200) == QTime(0,0,0,100));
    CHECK("addSecs neg wrap", QTime(0,0,0,100).addSecs(-1) == QTime(23,59,59,100));
    CHECK("msecsTo", QTime(10,0,0,0).msecsTo(QTime(11,0,0,0)) == 3600000);
    CHECK("secsTo", QTime(10,0,0,0).secsTo(QTime(11,0,30,0)) == 3630);

    // QDateTime UTC
    QDateTime epoch = QDateTime::fromMSecsSinceEpoch(0, Qt::UTC);
    CHECK("epoch valid", epoch.isValid());
    CHECK("epoch date", epoch.date() == QDate(1970,1,1));
    CHECK("epoch time", epoch.time() == QTime(0,0,0,0));
    CHECK("epoch toMSecs", epoch.toMSecsSinceEpoch() == 0);
    CHECK("epoch spec utc", epoch.timeSpec() == Qt::UTC);

    QDateTime dt(QDate(2024,2,29), QTime(23,59,59,500), Qt::UTC);
    CHECK("dt valid", dt.isValid());
    CHECK("dt addMSecs rollover", dt.addMSecs(600).date() == QDate(2024,3,1));
    CHECK("dt addDays", dt.addDays(1).date() == QDate(2024,3,1));
    CHECK("dt addMonths clamp", QDateTime(QDate(2024,1,31), QTime(12,0,0,0), Qt::UTC).addMonths(1).date() == QDate(2024,2,29));
    CHECK("dt addYears clamp", QDateTime(QDate(2024,2,29), QTime(12,0,0,0), Qt::UTC).addYears(1).date() == QDate(2025,2,28));
    CHECK("dt toSecs", epoch.toSecsSinceEpoch() == 0);

    // OffsetFromUTC
    QDateTime off = QDateTime::fromMSecsSinceEpoch(0, Qt::OffsetFromUTC, 3*3600);
    CHECK("offset date/time", off.date()==QDate(1970,1,1) && off.time()==QTime(3,0,0,0));
    CHECK("offset epoch back", off.toMSecsSinceEpoch()==0);
    CHECK("offset value", off.offsetFromUtc()==10800);
    CHECK("toUTC from offset", off.toUTC().time() == QTime(0,0,0,0));

    // negative epoch
    QDateTime pre = QDateTime::fromMSecsSinceEpoch(-2208988800000LL, Qt::UTC); // 1900-01-01
    CHECK("pre epoch 1900", pre.date() == QDate(1900,1,1));

    // invalid datetime
    QDateTime bad(QDate(2023,2,29), QTime(0,0,0,0), Qt::UTC);
    CHECK("invalid datetime", !bad.isValid() && bad.toMSecsSinceEpoch()==0);

    std::fprintf(stderr, "Failures: %d\n", failures);
    return failures ? 1 : 0;
}
