// Example 4: Class with Q_PROPERTY
// Source:
//   class PropertyObject : public QObject {
//       Q_OBJECT
//       Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)
//       Q_PROPERTY(QString name READ name WRITE setName)
//   public:
//       int value() const;
//       void setValue(int);
//       QString name() const;
//       void setName(const QString&);
//   Q_SIGNALS:
//       void valueChanged(int);
//   private:
//       int m_value = 0;
//       QString m_name;
//   };

#include <QObject>
#include <QString>

class PropertyObject : public QObject {
    Q_OBJECT
    Q_PROPERTY(int value READ value WRITE setValue NOTIFY valueChanged)
    Q_PROPERTY(QString name READ name WRITE setName)
public:
    explicit PropertyObject(QObject *parent = nullptr) : QObject(parent) {}
    int value() const;
    void setValue(int v);
    QString name() const;
    void setName(const QString &n);
Q_SIGNALS:
    void valueChanged(int);
private:
    int m_value = 0;
    QString m_name;
};

// Generated structure (simplified):
//
// template <> constexpr inline auto PropertyObject::qt_create_metaobjectdata<...>()
// {
//     QtMocHelpers::StringRefStorage qt_stringData {
//         "PropertyObject",
//         "value",
//         "int",
//         "setValue",
//         "name",
//         "QString",
//         "setName",
//         "valueChanged"
//     };
//
//     // Properties array:
//     //   Property 0: value
//     //     nameIdx=1("value"), typeIdx=2("int"),
//     //     flags=Readable|Writable|Designable|Scriptable|Stored
//     //     notifySignalIndex=0 (relative to class, points to valueChanged)
//     //     revision=0
//     //
//     //   Property 1: name
//     //     nameIdx=4("name"), typeIdx=5("QString"),
//     //     flags=Readable|Writable|Designable|Scriptable|Stored
//     //     notifySignalIndex=-1 (no NOTIFY)
//     //     revision=0
//
//     // Methods: value(), setValue(), name(), setName()
//     // Signals: valueChanged(int)
//
//     return QtMocHelpers::metaObjectData<PropertyObject, void>(
//         QMC::MetaObjectFlag{}, qt_stringData,
//         qt_methods, qt_properties, qt_enums
//     );
// }
//
// int PropertyObject::value() const { return m_value; }
// void PropertyObject::setValue(int v) {
//     if (m_value != v) {
//         m_value = v;
//         emit valueChanged(m_value);
//     }
// }
// QString PropertyObject::name() const { return m_name; }
// void PropertyObject::setName(const QString &n) { m_name = n; }
//
// void PropertyObject::valueChanged(int _t1)
// {
//     QMetaObject::activate(this, &staticMetaObject, 0, &_t1);
// }
//
// int PropertyObject::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
// {
//     _id = QObject::qt_metacall(_c, _id, _a);
//     if (_id < 0) return _id;
//     if (_c == QMetaObject::ReadProperty) {
//         switch (_id) {
//         case 0: _a[0] = new int(value()); break;
//         case 1: _a[0] = new QString(name()); break;
//         default: ;
//         }
//     } else if (_c == QMetaObject::WriteProperty) {
//         switch (_id) {
//         case 0: setValue((*reinterpret_cast< int*>(_a[1]))); break;
//         case 1: setName((*reinterpret_cast< QString*>(_a[1]))); break;
//         default: ;
//         }
//     }
//     return _id;
// }
//
// Key observations:
// - Q_PROPERTY adds both a getter method AND a setter method to methods array
// - NOTIFY creates a link from property to signal index
// - qt_metacall handles ReadProperty/WriteProperty/ResetProperty calls
// - Property index is independent from method index
// - Each property stores its type as a string index OR static metatype ID
// - revision field enables property evolution
