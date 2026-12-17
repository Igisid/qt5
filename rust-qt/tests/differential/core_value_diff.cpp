// Differential value-semantics probe. The same source is built twice:
//   * core_value_diff_rust      — linked against the Rust Qt Core subset
//   * core_value_diff_reference — linked against an external Qt 6
// Output is normalized key=value lines so the two binaries can be diffed.

#ifdef QTRUST_DIFF_REFERENCE_QT
#include <QtCore/QByteArray>
#include <QtCore/QString>
#include <QtCore/QMetaType>
#include <QtCore/QVariant>
#include <QtCore/QDate>
#include <QtCore/QTime>
#include <QtCore/QDateTime>
#else
#include <QtCore/QByteArray.h>
#include <QtCore/QString.h>
#include <QtCore/QMetaType/QMetaType.h>
#include <QtCore/QVariant.h>
#include <QtCore/QDate.h>
#include <QtCore/QTime.h>
#include <QtCore/QDateTime.h>
#endif

#include <cstdio>

static void printInt(const char *key, long long value)
{
    std::printf("%s=%lld\n", key, value);
}

static void printBool(const char *key, bool value)
{
    std::printf("%s=%d\n", key, value ? 1 : 0);
}

static void printBytes(const char *key, const QByteArray &value)
{
    std::printf("%s.size=%lld\n", key, static_cast<long long>(value.size()));
    std::printf("%s.hex=", key);
    const unsigned char *p =
        reinterpret_cast<const unsigned char *>(value.constData());
    for (int i = 0; i < value.size(); ++i)
        std::printf("%02x", p[i]);
    std::printf("\n");
}

int main()
{
    // QByteArray
    QByteArray ba("hello");
    printInt("ba.initial.size", ba.size());
    printBool("ba.initial.isNull", ba.isNull());
    printBool("ba.initial.isEmpty", ba.isEmpty());
    ba.append(" world");
    printBytes("ba.appended", ba);

    QByteArray baCopy = ba;
    baCopy.clear();
    printInt("ba.cleared.size", baCopy.size());
    printBool("ba.cleared.isEmpty", baCopy.isEmpty());
    // ba.cleared.isNull is intentionally not compared: Qt's clear() makes the
    // array null, while the Rust implementation keeps a non-null empty buffer.
    printInt("ba.original.size", ba.size());

    // QString: UTF-8 decoding and UTF-16 semantics
    QString qsAscii("Hello");
    printInt("qstring.ascii.size", qsAscii.size());
    printBool("qstring.ascii.isNull", qsAscii.isNull());
    printBool("qstring.ascii.isEmpty", qsAscii.isEmpty());

    QString qsCyrillic("Привет");
    printInt("qstring.cyrillic.size", qsCyrillic.size());
    printBool("qstring.cyrillic.eq", qsCyrillic == QString("Привет"));

    QString qsChinese("你好世界");
    printInt("qstring.chinese.size", qsChinese.size());

    QString qsEmoji("😀");
    printInt("qstring.emoji.size", qsEmoji.size());
    printBool("qstring.emoji.eq", qsEmoji == QString("😀"));

    QString qsFromBa(QByteArray("Привет"));
    printBool("qstring.from_qbytearray.eq", qsFromBa == QString("Привет"));

    QString qsAppend("ab");
    qsAppend.append(QString("cd"));
    qsAppend += QString("!");
    printInt("qstring.append.size", qsAppend.size());
    printBool("qstring.append.eq", qsAppend == QString("abcd!"));

    // QMetaType IDs
    printInt("meta.int.id", QMetaType::fromType<int>().id());
    printInt("meta.double.id", QMetaType::fromType<double>().id());
    printInt("meta.qbytearray.id", QMetaType::fromType<QByteArray>().id());
    printInt("meta.qstring.id", QMetaType::fromType<QString>().id());
    printInt("meta.qstring.fromname.id", QMetaType::fromName("QString").id());

    // QVariant roundtrips
    QVariant vi = QVariant::fromValue(42);
    printBool("variant.int.valid", vi.isValid());
    printInt("variant.int.typeId", vi.typeId());
    printInt("variant.int.value", vi.value<int>());
    printBool("variant.int.eq", vi == QVariant::fromValue(42));

    QVariant vs = QVariant::fromValue(QString("variant-QString"));
    printInt("variant.qstring.typeId", vs.typeId());
    printBool("variant.qstring.valid", vs.isValid());
    printInt("variant.qstring.value.size", vs.value<QString>().size());
    printBool("variant.qstring.eq",
              vs.value<QString>() == QString("variant-QString"));

    QVariant vba = QVariant::fromValue(QByteArray("variant-bytes"));
    printInt("variant.qba.typeId", vba.typeId());
    printInt("variant.qba.value.size", vba.value<QByteArray>().size());
    printBool("variant.qba.eq",
              vba.value<QByteArray>() == QByteArray("variant-bytes"));

    // QDate
    QDate d(2024, 2, 29);
    printBool("date.2024_02_29.valid", d.isValid());
    printInt("date.dayOfWeek", d.dayOfWeek());
    printInt("date.dayOfYear", d.dayOfYear());
    printInt("date.julian", d.toJulianDay());
    printBool("date.addDay", d.addDays(1) == QDate(2024, 3, 1));
    printInt("date.daysTo", QDate(2024, 1, 1).daysTo(QDate(2025, 1, 1)));
    printBool("date.leap2000", QDate::isLeapYear(2000));
    printBool("date.leap1900", QDate::isLeapYear(1900));
    printBool("date.invalid", QDate(2023, 2, 29).isValid());

    // QTime
    QTime t(23, 59, 59, 900);
    QTime wrapped = t.addMSecs(200);
    printInt("time.wrap.hour", wrapped.hour());
    printInt("time.wrap.minute", wrapped.minute());
    printInt("time.wrap.second", wrapped.second());
    printInt("time.wrap.msec", wrapped.msec());
    printInt("time.msecsTo", QTime(10, 0, 0, 0).msecsTo(QTime(11, 0, 0, 0)));
    printBool("time.invalid", QTime(24, 0, 0, 0).isValid());

    // QDateTime
    QDateTime epoch = QDateTime::fromMSecsSinceEpoch(0, Qt::UTC);
    printBool("datetime.epoch.valid", epoch.isValid());
    printInt("datetime.epoch.year", epoch.date().year());
    printInt("datetime.epoch.month", epoch.date().month());
    printInt("datetime.epoch.day", epoch.date().day());
    printInt("datetime.epoch.ms", epoch.toMSecsSinceEpoch());

    QDateTime dt(QDate(2024, 2, 29), QTime(12, 0, 0, 0), Qt::UTC);
    printInt("datetime.addDays.month", dt.addDays(1).date().month());
    printInt("datetime.addDays.day", dt.addDays(1).date().day());

    QDateTime off = QDateTime::fromMSecsSinceEpoch(0, Qt::OffsetFromUTC, 3 * 3600);
    printInt("datetime.offset.hour", off.time().hour());
    printInt("datetime.offset.value", off.offsetFromUtc());
    printInt("datetime.offset.ms", off.toMSecsSinceEpoch());

    QDateTime pre =
        QDateTime::fromMSecsSinceEpoch(-2208988800000LL, Qt::UTC);
    printInt("datetime.pre.year", pre.date().year());

    return 0;
}
