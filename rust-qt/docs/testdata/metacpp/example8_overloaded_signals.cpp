// Example 8: Class with overloaded signals
// Source:
//   class OverloadedSignals : public QObject {
//       Q_OBJECT
//   Q_SIGNALS:
//       void changed();
//       void changed(int);
//       void changed(int, const QString&);
//   };

#include <QObject>
#include <QString>

class OverloadedSignals : public QObject {
    Q_OBJECT
Q_SIGNALS:
    void changed();
    void changed(int);
    void changed(int, const QString &);
};

// Generated structure (simplified):
//
// template <> constexpr inline auto OverloadedSignals::qt_create_metaobjectdata<...>()
// {
//     QtMocHelpers::StringRefStorage qt_stringData {
//         "OverloadedSignals",
//         "changed",
//         "int",
//         "QString"
//     };
//
//     // Methods array (signals only):
//     //   Signal 0: changed()
//     //     nameIdx=1("changed"), argc=0
//     //     flags=MethodSignal | AccessPublic
//     //     returnType=43(void)
//     //
//     //   Signal 1: changed(int)
//     //     nameIdx=1("changed"), argc=1
//     //     flags=MethodSignal | AccessPublic | MethodCloned
//     //     returnType=2("int")
//     //
//     //   Signal 2: changed(int,QString)
//     //     nameIdx=1("changed"), argc=2
//     //     flags=MethodSignal | AccessPublic | MethodCloned
//     //     returnType=2("int")
//     //     paramTypes={2("int"), 3("QString")}
//     //     paramNames={}
//
//     return QtMocHelpers::metaObjectData<OverloadedSignals, void>(
//         QMC::MetaObjectFlag{}, qt_stringData,
//         qt_methods, qt_properties, qt_enums
//     );
// }
//
// void OverloadedSignals::changed()
// {
//     QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
// }
//
// void OverloadedSignals::changed(int _t1)
// {
//     QMetaObject::activate(this, &staticMetaObject, 1, &_t1);
// }
//
// void OverloadedSignals::changed(int _t1, const QString &_t2)
// {
//     QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
// }
//
// Key observations:
// - All overloaded signals share the same name string index
// - Overloaded signals after the first get MethodCloned flag
// - Return type of overloaded signal is the first parameter type
// - Each overload gets its own signal index (0, 1, 2)
// - connect/disconnect uses normalized signature matching:
//     connect(obj, &OverloadedSignals::changed, ...) resolves at compile-time
//     connect(obj, SIGNAL(changed()), ...) resolves at runtime by name+types
// - moc doesn't need to disambiguate — the pointer-to-member syntax does it
// - QMetaObject::indexOfSignal("changed()") returns index 0
// - QMetaObject::indexOfSignal("changed(int)") returns index 1
