// Example 1: Basic QObject subclass
// Source:
//   class BasicObject : public QObject {
//       Q_OBJECT
//   public:
//       explicit BasicObject(QObject *parent = nullptr);
//   };
//
// This is what modern Qt 6 (rev 13) moc generates for a minimal QObject subclass.
// Uses constexpr templates via QtMocHelpers::metaObjectData().
//
// Key observations:
// - Static meta-object is a constexpr-constructed QMetaObject
// - All strings are pooled in a single StringRefStorage
// - Methods/enums/properties stored in UintData containers
// - Signal index 0: destroyed(QObject*)
// - Signal index 1: objectNameChanged(QString, QPrivateSignal)

#include <QObject>

class BasicObject : public QObject {
    Q_OBJECT
public:
    explicit BasicObject(QObject *parent = nullptr) : QObject(parent) {}
};

// Generated structure (simplified):
//
// // String table registration
// template <> constexpr inline auto BasicObject::qt_create_metaobjectdata<qt_meta_tag_BasicObject_t>()
// {
//     QtMocHelpers::StringRefStorage qt_stringData {
//         "BasicObject",
//         "destroyed",
//         "QObject*",
//         "objectNameChanged",
//         "QString",
//         "QPrivateSignal"
//     };
//
//     // Signals: destroyed, objectNameChanged
//     // Slots: deleteLater (from QObject base)
//     // Properties: objectName (from QObject base)
//     // Enums: QPrivateSignal (from QObject base)
//
//     return QtMocHelpers::metaObjectData<BasicObject, void>(
//         QMC::MetaObjectFlag{},
//         qt_stringData,
//         qt_methods, qt_properties, qt_enums
//     );
// }
//
// Q_CONSTINIT const QMetaObject BasicObject::staticMetaObject = { {
//     &QObject::staticMetaObject,
//     qt_staticMetaObjectStaticContent.stringdata,
//     qt_staticMetaObjectStaticContent.data,
//     qt_static_metacall,
//     nullptr, // extradata
//     qt_staticMetaObjectRelocatingContent.metaTypes,
//     nullptr
// } };
//
// const QMetaObject *BasicObject::metaObject() const
// {
//     return QObject::d_ptr->metaObject
//         ? QObject::d_ptr->dynamicMetaObject()
//         : &staticMetaObject;
// }
//
// void *BasicObject::qt_metacast(const char *_clname)
// {
//     if (!_clname) return nullptr;
//     if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_BasicObject_t>.strings))
//         return static_cast<void*>(this);
//     return QObject::qt_metacast(_clname);
// }
//
// int BasicObject::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
// {
//     _id = QObject::qt_metacall(_c, _id, _a);
//     if (_id < 0) return _id;
//     if (_c == QMetaObject::InvokeMetaMethod) {
//         // Methods are inherited from QObject
//     }
//     return _id;
// }
//
// // Signal emission functions
// void BasicObject::destroyed(QObject * _t)
// {
//     QMetaObject::activate(this, &staticMetaObject, 0, &_t);
// }
//
// void BasicObject::objectNameChanged(const QString & _t1, QPrivateSignal _t2)
// {
//     QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
// }
//
// QMetaConnection qt_staticMetaObjectAllSignals_BasicObject()
// {
//     // Returns connection for all-signals monitoring (internal)
// }
