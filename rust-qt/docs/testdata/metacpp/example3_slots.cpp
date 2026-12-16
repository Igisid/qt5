// Example 3: Class with slots
// Source:
//   class SlotObject : public QObject {
//       Q_OBJECT
//   public slots:
//       void process(int, const QString&);
//       void reset();
//   private slots:
//       void handleInternal();
//   };

#include <QObject>
#include <QString>

class SlotObject : public QObject {
    Q_OBJECT
public slots:
    void process(int, const QString &);
    void reset();
private slots:
    void handleInternal();
};

// Generated structure (simplified):
//
// template <> constexpr inline auto SlotObject::qt_create_metaobjectdata<...>()
// {
//     QtMocHelpers::StringRefStorage qt_stringData {
//         "SlotObject",
//         "process",
//         "int",
//         "QString",
//         "reset",
//         "handleInternal"
//     };
//
//     // Methods array:
//     //   Slot 0: process(int,QString)
//     //     nameIdx=1("process"), argc=2
//     //     paramTypes={2("int"),3("QString")}
//     //     paramNames={} (Qt doesn't track slot arg names)
//     //     flags=MethodSlot | AccessPublic
//     //
//     //   Slot 1: reset()
//     //     nameIdx=4("reset"), argc=0
//     //     flags=MethodSlot | AccessPublic
//     //
//     //   Slot 2: handleInternal()
//     //     nameIdx=5("handleInternal"), argc=0
//     //     flags=MethodSlot | AccessPrivate
//
//     return QtMocHelpers::metaObjectData<SlotObject, void>(
//         QMC::MetaObjectFlag{}, qt_stringData, qt_methods, qt_properties, qt_enums
//     );
// }
//
// void SlotObject::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
// {
//     if (_c == QMetaObject::InvokeMetaMethod) {
//         auto *_t = static_cast<SlotObject *>(_o);
//         Q_UNUSED(_t)
//         switch (_id) {
//         case 0: _t->process((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),
//                             (*reinterpret_cast< std::add_pointer_t<QString>>(_a[2]))); break;
//         case 1: _t->reset(); break;
//         case 2: _t->handleInternal(); break;
//         default: ;
//         }
//     }
// }
//
// void SlotObject::process(int _t1, const QString &_t2)
// {
//     // User implementation - no signal activation logic
// }
//
// void SlotObject::reset()
// {
//     // User implementation
// }
//
// void SlotObject::handleInternal()
// {
//     // User implementation
// }
//
// Key observations:
// - Slots are included in the methods array AFTER signals
// - Method index starts from 0 for signals, then continues with slots
// - qt_static_metacall switches on _id to dispatch slot calls
// - Private slots are included with AccessPrivate flag
// - Parameter names for slots are NOT tracked by moc
