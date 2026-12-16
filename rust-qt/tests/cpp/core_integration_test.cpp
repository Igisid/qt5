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

static int fails = 0;
#define OK(name, cond) do { if(!(cond)){ std::fprintf(stderr,"FAIL: %s\n",name); ++fails; } else { std::fprintf(stderr,"OK: %s\n",name);} } while(0)

int main(){
    QByteArray ba("hello");
    OK("QByteArray size", ba.size()==5);
    OK("QByteArray data", std::string(ba.constData(), ba.size())=="hello");

    const unsigned short hello16[] = {'H','e','l','l','o',0};
    QString s(hello16);
    OK("QString not empty", !s.isEmpty());
    OK("QString size", s.size()==5);

    QMetaType mtInt(QMetaType::Int);
    OK("QMetaType Int valid", mtInt.isValid());
    OK("QMetaType Int size", mtInt.sizeOf() == (int)sizeof(int));

    QVariant v(42);
    OK("QVariant int valid", v.isValid());
    OK("QVariant value<int>", v.value<int>() == 42);

    QVariant vba(QByteArray("bytes"));
    OK("QVariant QByteArray valid", vba.isValid());
    QByteArray vbaOut = vba.value<QByteArray>();
    OK("QVariant QByteArray roundtrip", std::string(vbaOut.constData(), vbaOut.size())=="bytes");

    QDate d(2024,2,29);
    OK("QDate leap", d.isValid() && d.addDays(1) == QDate(2024,3,1));
    QTime t(23,59,59,500);
    OK("QTime addMSecs", t.addMSecs(600) == QTime(0,0,0,100));
    QDateTime dt(QDate(2024,2,29), QTime(12,0,0,0), Qt::UTC);
    OK("QDateTime valid", dt.isValid());
    OK("QDateTime epoch", QDateTime::fromMSecsSinceEpoch(0, Qt::UTC).date() == QDate(1970,1,1));

    std::fprintf(stderr, "Failures: %d\n", fails);
    return fails?1:0;
}
