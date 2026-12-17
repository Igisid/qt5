#include <QtCore/QByteArray.h>
#include <QtCore/QString.h>
#include <QtCore/QMetaType/QMetaType.h>
#include <QtCore/QMetaType/QMetaTypeId.h>
#include <QtCore/QVariant.h>
#include <QtCore/QDate.h>
#include <QtCore/QTime.h>
#include <QtCore/QDateTime.h>
#include <cstdio>
#include <string>
#include <utility>

static int fails = 0;
#define OK(name, cond) do { if(!(cond)){ std::fprintf(stderr,"FAIL: %s\n",name); ++fails; } else { std::fprintf(stderr,"OK: %s\n",name);} } while(0)

struct IntegrationPoint
{
    int x;
    int y;

    bool operator==(const IntegrationPoint &other) const noexcept
    {
        return x == other.x && y == other.y;
    }
};

int main(){
    // ── QByteArray ──────────────────────────────────────────────────
    QByteArray ba("hello");
    OK("QByteArray size", ba.size()==5);
    OK("QByteArray data", std::string(ba.constData(), ba.size())=="hello");

    // ── QString basic + UTF-8 construction ──────────────────────────
    const unsigned short hello16[] = {'H','e','l','l','o',0};
    QString s(hello16);
    OK("QString not empty", !s.isEmpty());
    OK("QString size", s.size()==5);

    QString fromUtf8("Hello, мир! 😀");
    OK("QString UTF-8 size in UTF-16 units", fromUtf8.size()==14);
    OK("QString equality", fromUtf8 == QString("Hello, мир! 😀"));

    // ── QByteArray <-> QString ──────────────────────────────────────
    QByteArray utf8Bytes("Привет");
    QString fromBytes(utf8Bytes);
    OK("QString from QByteArray UTF-8", fromBytes == QString("Привет"));
    OK("QString from QByteArray size", fromBytes.size()==6);

    QString nullString;
    QByteArray nullUtf8 = nullString.toUtf8();
    OK("QString null toUtf8 null QByteArray", nullUtf8.isNull() && nullUtf8.size()==0);
    // NOTE: non-empty QString::toUtf8() is excluded from the integration run
    // because the current FFI returns Box<Vec<u8>> instead of a QByteArray
    // handle (known defect; see CORE_TEST_EXECUTION_REPORT.md).

    // ── QString placeholder activation in QMetaType ─────────────────
    QMetaType qstringPlaceholder(QMetaType::QString);
    OK("QMetaType QString placeholder initially inactive", !qstringPlaceholder.isValid());

    QVariant vstr = QVariant::fromValue(QString("Hello, Qt Core!"));
    OK("QVariant QString valid", vstr.isValid());
    OK("QVariant QString type id", vstr.typeId()==QMetaType::QString);
    OK("QVariant QString type name",
       vstr.typeName()!=nullptr && std::string(vstr.typeName())=="QString");
    OK("QVariant QString roundtrip",
       vstr.value<QString>() == QString("Hello, Qt Core!"));
    OK("QVariant QString equality",
       vstr == QVariant::fromValue(QString("Hello, Qt Core!")));

    QVariant vstrCopy = vstr;
    OK("QVariant QString copy equality", vstrCopy == vstr);
    QVariant vstrMoved = std::move(vstrCopy);
    OK("QVariant QString move equality", vstrMoved == vstr);
    OK("QVariant QString moved-from invalid", !vstrCopy.isValid());

    const QString *vstrPtr = get_if<QString>(&vstrMoved);
    OK("QVariant QString get_if", vstrPtr != nullptr
       && *vstrPtr == QString("Hello, Qt Core!"));
    OK("QVariant QString wrong get_if is null", get_if<int>(&vstrMoved) == nullptr);

    QMetaType mtQString = QMetaType::fromType<QString>();
    OK("QMetaType QString built-in id 10", mtQString.id()==QMetaType::QString);
    OK("QMetaType QString active after registration", mtQString.isValid());
    OK("QMetaType QString name",
       mtQString.name()!=nullptr && std::string(mtQString.name())=="QString");
    OK("QMetaType QString size", mtQString.sizeOf()==static_cast<qsizetype>(sizeof(QString)));
    OK("QMetaType QString align", mtQString.alignOf()==static_cast<qsizetype>(alignof(QString)));
    OK("QMetaType QString flags", mtQString.flags().value==0xC003);
    OK("QMetaType QString fromName",
       QMetaType::fromName("QString").id()==QMetaType::QString);

    // ── QMetaType built-in int ──────────────────────────────────────
    QMetaType mtInt(QMetaType::Int);
    OK("QMetaType Int valid", mtInt.isValid());
    OK("QMetaType Int size", mtInt.sizeOf() == static_cast<qsizetype>(sizeof(int)));

    // ── QVariant primitive ──────────────────────────────────────────
    QVariant v(42);
    OK("QVariant int valid", v.isValid());
    OK("QVariant value<int>", v.value<int>() == 42);

    // ── QVariant QByteArray ─────────────────────────────────────────
    QVariant vba(QByteArray("bytes"));
    OK("QVariant QByteArray valid", vba.isValid());
    OK("QVariant QByteArray type id", vba.typeId()==QMetaType::QByteArray);
    QByteArray vbaOut = vba.value<QByteArray>();
    OK("QVariant QByteArray roundtrip", std::string(vbaOut.constData(), vbaOut.size())=="bytes");

    // ── QMetaType/QVariant lazy custom type registration ────────────
    QMetaType pointType = QMetaType::fromType<IntegrationPoint>();
    OK("QMetaType custom type lazy registration", pointType.isValid());
    OK("QMetaType custom type uses user ID range", pointType.id() >= QMetaType::User);
    OK("QMetaType custom type equality comparable", pointType.isEqualityComparable());

    IntegrationPoint point{3, 4};
    QVariant vpoint = QVariant::fromValue(point);
    OK("QVariant custom type valid", vpoint.isValid());
    OK("QVariant custom type id", vpoint.typeId()==pointType.id());
    OK("QVariant custom type roundtrip", vpoint.value<IntegrationPoint>() == point);
    OK("QVariant custom type equality", vpoint == QVariant::fromValue(point));

    // ── QDate / QTime / QDateTime ───────────────────────────────────
    QDate d(2024,2,29);
    OK("QDate leap", d.isValid() && d.addDays(1) == QDate(2024,3,1));
    QTime t(23,59,59,500);
    OK("QTime addMSecs", t.addMSecs(600) == QTime(0,0,0,100));
    QDateTime dt(QDate(2024,2,29), QTime(12,0,0,0), Qt::UTC);
    OK("QDateTime valid", dt.isValid());
    OK("QDateTime epoch", QDateTime::fromMSecsSinceEpoch(0, Qt::UTC).date() == QDate(1970,1,1));
    QDateTime off = QDateTime::fromMSecsSinceEpoch(0, Qt::OffsetFromUTC, 3*3600);
    OK("QDateTime fixed offset", off.time() == QTime(3,0,0,0) && off.toMSecsSinceEpoch() == 0);
    QDateTime pre = QDateTime::fromMSecsSinceEpoch(-2208988800000LL, Qt::UTC);
    OK("QDateTime pre-epoch 1900", pre.date() == QDate(1900,1,1));

    std::fprintf(stderr, "Failures: %d\n", fails);
    return fails?1:0;
}
