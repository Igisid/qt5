// Example 6: Class with Q_INVOKABLE
// Source:
//   class InvokableObject : public QObject {
//       Q_OBJECT
//   public:
//       Q_INVOKABLE void doWork(int times);
//       Q_INVOKABLE QString getName() const;
//       Q_INVOKABLE int compute(int a, int b);
//   };

#include <QObject>
#include <QString>

class InvokableObject : public QObject {
    Q_OBJECT
public:
    explicit InvokableObject(QObject *parent = nullptr) : QObject(parent) {}
    Q_INVOKABLE void doWork(int times);
    Q_INVOKABLE QString getName() const;
    Q_INVOKABLE int compute(int a, int b);
};

// Generated structure (simplified):
//
// template <> constexpr inline auto InvokableObject::qt_create_metaobjectdata<...>()
// {
//     QtMocHelpers::StringRefStorage qt_stringData {
//         "InvokableObject",
//         "doWork",
//         "getName",
//         "compute"
//     };
//
//     // Methods array:
//     //   Method 0: doWork(int)
//     //     nameIdx=1("doWork"), argc=1, flags=MethodMethod | AccessPublic
//     //     returnType=43(void), paramTypes={2("int")}, paramNames={}
//     //
//     //   Method 1: getName() const
//     //     nameIdx=2("getName"), argc=0, flags=MethodMethod | AccessPublic | MethodIsConst
//     //     returnType=3("QString")
//     //
//     //   Method 2: compute(int,int)
//     //     nameIdx=3("compute"), argc=2
//     //     flags=MethodMethod | AccessPublic
//     //     returnType=2("int"), paramTypes={2("int"), 2("int")}
//
//     // Q_INVOKABLE methods are stored as MethodMethod (not Signal or Slot)
//     // They are invoked via:
//     //   QMetaMethod::invoke(obj, "doWork", Q_ARG(int, 5));
//     //   obj->metaObject()->method(obj->metaObject()->indexOfMethod("doWork(int)"))
//     //     .invoke(obj, Q_ARG(int, 5));
//
// Key observations:
// - Q_INVOKABLE methods are MethodMethod type (QMETHOD_CODE)
// - They appear in the same method array as regular public/protected methods
// - const Q_INVOKABLE methods get MethodIsConst flag
// - They support dynamic invocation via QMetaMethod::invoke()
// - Parameter names are NOT tracked for Q_INVOKABLE methods
// - Unlike slots, they don't get static_metacall dispatch entries in some configurations
