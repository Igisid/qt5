// Example 9: Class with custom argument types (registered via qRegisterMetaType)
// Source:
//   struct CustomData {
//       int id;
//       QString text;
//   };
//   Q_DECLARE_METATYPE(CustomData)
//
//   class CustomTypeObject : public QObject {
//       Q_OBJECT
//   Q_SIGNALS:
//       void dataReady(const CustomData&);
//       void customEvent(CustomData);
//   public slots:
//       void handleData(const CustomData&);
//   };

#include <QObject>
#include <QString>

struct CustomData {
    int id;
    QString text;
};
Q_DECLARE_METATYPE(CustomData)

class CustomTypeObject : public QObject {
    Q_OBJECT
Q_SIGNALS:
    void dataReady(const CustomData &);
    void customEvent(CustomData);
public slots:
    void handleData(const CustomData &);
};

// Generated structure (simplified):
//
// template <> constexpr inline auto CustomTypeObject::qt_create_metaobjectdata<...>()
// {
//     QtMocHelpers::StringRefStorage qt_stringData {
//         "CustomTypeObject",
//         "dataReady",
//         "handleData",
//         "customEvent"
//     };
//
//     // Methods:
//     //   Signal 0: dataReady(const CustomData&)
//     //     flags=MethodSignal | AccessPublic
//     //     returnType=IsUnresolvedType | TypeNameIndex("CustomData")
//     //     paramTypes={IsUnresolvedType | TypeNameIndex("CustomData")}
//     //
//     //   Signal 1: customEvent(CustomData)
//     //     flags=MethodSignal | AccessPublic
//     //     returnType=IsUnresolvedType | TypeNameIndex("CustomData")
//     //     paramTypes={IsUnresolvedType | TypeNameIndex("CustomData")}
//     //
//     //   Slot 0: handleData(const CustomData&)
//     //     flags=MethodSlot | AccessPublic
//     //     returnType=IsUnresolvedType | TypeNameIndex("CustomData")
//     //     paramTypes={IsUnresolvedType | TypeNameIndex("CustomData")}
//
//     // Metatype array:
//     //   At index: QMetaType::fromType<CustomData>().iface()
//     //   (resolved at runtime via qRegisterMetaType<CustomData>())
//
//     return QtMocHelpers::metaObjectData<CustomTypeObject, void>(
//         QMC::MetaObjectFlag{}, qt_stringData,
//         qt_methods, qt_properties, qt_enums
//     );
// }
//
// void CustomTypeObject::dataReady(const CustomData &_t1)
// {
//     QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
// }
//
// void CustomTypeObject::customEvent(CustomData _t1)
// {
//     QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
// }
//
// void CustomTypeObject::handleData(const CustomData &_t1)
// {
// }
//
// Key observations:
// - Custom types that are not built-in use IsUnresolvedType flag
// - The type name index points into the string table for runtime lookup
// - qMetaTypeId<CustomData>() returns 0 until qRegisterMetaType() is called
// - Queued connections require the type to be registered before first use
// - If type is not registered, queued connection silently fails (returns nullptr)
// - The string "CustomData" is registered in the string table even though it's custom
// - At runtime, QMetaObjectPrivate::typeFromTypeInfo() resolves IsUnresolvedType to actual type ID
// - For const types, const qualifier is stripped in the type name
