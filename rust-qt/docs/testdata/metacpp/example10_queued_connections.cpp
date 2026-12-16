// Example 10: Class with queued connections
// Source:
//   class QueueableObject : public QObject {
//       Q_OBJECT
//   Q_SIGNALS:
//       void ready(int, QString);
//       void done();
//   public slots:
//       void process(int value, const QString &text);
//   };

#include <QObject>
#include <QString>

class QueueableObject : public QObject {
    Q_OBJECT
Q_SIGNALS:
    void ready(int, QString);
    void done();
public slots:
    void process(int value, const QString &text);
};

// This example demonstrates what happens at runtime with queued connections:
//
// 1. Signal emission (in doActivate):
//    ready(42, "hello"):
//    - argv[0] = nullptr (return type)
//    - argv[1] = pointer to int value 42
//    - argv[2] = pointer to QString "hello"
//    - QMetaObject::activate(this, &staticMetaObject, 0, argv)
//
// 2. For AutoConnection to another thread:
//    queued_activate(sender, 0, connection, argv):
//    - argumentTypes = [QMetaType::Int, QMetaType::QString, 0]
//      (obtained from signal's QMetaMethod::parameterMetaType())
//    - Lock receiver's mutex
//    - Copy arguments:
//        int copiedInt = *reinterpret_cast<int*>(argv[1])
//        QString copiedString(*reinterpret_cast<QString*>(argv[2]))
//        (via QMetaType::create() for each arg)
//    - Create QQueuedMetaCallEvent with copied args
//    - QCoreApplication::postEvent(receiver, event)
//
// 3. Event processing in receiver thread:
//    QCoreApplication::event(event):
//    - QQueuedMetaCallEvent dispatched
//    - placeMetaCall(receiver):
//      - QMetaObject::metacall(receiver, InvokeMetaMethod, method_index, argv)
//      - Calls slot via qt_static_metacall switch
//
// 4. Event cleanup (QQueuedMetaCallEvent dtor):
//    - For each arg, call QMetaType::destroy()
//    - Free allocated argument arrays

// Static meta-data generated for this class:
//
// template <> constexpr inline auto QueueableObject::qt_create_metaobjectdata<...>()
// {
//     QtMocHelpers::StringRefStorage qt_stringData {
//         "QueueableObject",
//         "ready",
//         "done",
//         "process"
//     };
//
//     // Methods:
//     //   Signal 0: ready(int,QString)
//     //     nameIdx=1("ready"), argc=2
//     //     paramTypes={2("int"), 3("QString")}
//     //     paramNames={}
//     //     returnType=2("int")
//     //     flags=MethodSignal | AccessPublic
//     //
//     //   Signal 1: done()
//     //     nameIdx=2("done"), argc=0
//     //     returnType=43(void)
//     //     flags=MethodSignal | AccessPublic
//     //
//     //   Slot 0: process(int,QString)
//     //     nameIdx=3("process"), argc=2
//     //     paramTypes={2("int"), 3("QString")}
//     //     flags=MethodSlot | AccessPublic
//     //     returnType=43(void)
//
//     // Metatype array:
//     //   0: QMetaType::fromType<int>().iface()
//     //   1: QMetaType::fromType<QString>().iface()
//     //   2: QMetaType::fromType<int>().iface()  (for slot return void)
//     //   3: QMetaType::fromType<QString>().iface()
//     //   4: QMetaType::fromType<void>().iface()
//     //   5: QMetaType::fromType<int>().iface()
//     //   6: QMetaType::fromType<QString>().iface()
//
//     return QtMocHelpers::metaObjectData<QueueableObject, void>(
//         QMC::MetaObjectFlag{}, qt_stringData,
//         qt_methods, qt_properties, qt_enums
//     );
// }
//
// Key observations for Rust implementation:
// - Queued connections need: type IDs, copy constructors, and destructors
// - QMetaType::copyCtr() and QMetaType::dtor() are the critical functions
// - Argument arrays are void** with type metadata following the data
// - QQueuedMetaCallEvent stores: void** args[], QMetaType types[]
// - Layout: [void* arg1, void* arg2, ..., QMetaType return, QMetaType arg1, ...]
// - Rust must replicate: type ID → copy function + destroy function mapping
// - Must handle: inline types (int < sizeof(ArgValueStorage)) vs heap types
