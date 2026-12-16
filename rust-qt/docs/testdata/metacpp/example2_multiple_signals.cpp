// Example 2: Multiple signals with arguments
// Source:
//   class MultiSignalObject : public QObject {
//       Q_OBJECT
//   public:
//       void emitAll();
//   Q_SIGNALS:
//       void valueChanged(int);
//       void valueChanged(int, const QString&);
//       void errorOccurred(QString, int);
//       void finished();
//   };

#include <QObject>
#include <QString>

class MultiSignalObject : public QObject {
    Q_OBJECT
public:
    explicit MultiSignalObject(QObject *parent = nullptr) : QObject(parent) {}
    void emitAll();
Q_SIGNALS:
    void valueChanged(int);
    void valueChanged(int, const QString &);
    void errorOccurred(QString, int);
    void finished();
};

// Generated structure (simplified):
//
// template <> constexpr inline auto MultiSignalObject::qt_create_metaobjectdata<...>()
// {
//     QtMocHelpers::StringRefStorage qt_stringData {
//         "MultiSignalObject",
//         "valueChanged",
//         "int",
//         "QString",
//         "errorOccurred",
//         "finished"
//     };
//
//     // Methods array:
//     //   Signal 0: valueChanged(int)
//     //     nameIdx=1("valueChanged"), argc=1, paramTypes={2("int")}, paramNames={}
//     //     flags=MethodSignal | AccessPublic
//     //     returnType=2("int")
//     //
//     //   Signal 1: valueChanged(int,QString)
//     //     nameIdx=1("valueChanged"), argc=2, paramTypes={2("int"),3("QString")}
//     //     flags=MethodSignal | AccessPublic | MethodCloned
//     //     returnType=2("int")
//     //
//     //   Signal 2: errorOccurred(QString,int)
//     //     nameIdx=4("errorOccurred"), argc=2, paramTypes={3("QString"),2("int")}
//     //     flags=MethodSignal | AccessPublic
//     //     returnType=2("int")
//     //
//     //   Signal 3: finished()
//     //     nameIdx=5("finished"), argc=0
//     //     flags=MethodSignal | AccessPublic
//     //     returnType=43(void)
//
//     return QtMocHelpers::metaObjectData<MultiSignalObject, void>(
//         QMC::MetaObjectFlag{}, qt_stringData, qt_methods, qt_properties, qt_enums
//     );
// }
//
// void MultiSignalObject::valueChanged(int _t1)
// {
//     QMetaObject::activate(this, &staticMetaObject, 0, &_t1);
// }
//
// void MultiSignalObject::valueChanged(int _t1, const QString & _t2)
// {
//     QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
// }
//
// void MultiSignalObject::errorOccurred(QString _t1, int _t2)
// {
//     QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
// }
//
// void MultiSignalObject::finished()
// {
//     QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
// }
//
// void MultiSignalObject::emitAll()
// {
//     // Manual emission - all signals use QMetaObject::activate()
//     // Direct connections bypass the meta-object system at runtime
//     // Queued connections copy args via QMetaType system
// }
//
// Key observations:
// - Overloaded signals share the same string index for name
// - Overloaded signals get MethodCloned flag
// - Return type for signals is always the first parameter type (or void)
// - Each signal gets a dedicated emission function
// - QMetaObject::activate() handles direct/queued/auto connection dispatch
