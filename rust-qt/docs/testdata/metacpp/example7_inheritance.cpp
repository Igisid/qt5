// Example 7: Class with inheritance
// Source:
//   class Base : public QObject {
//       Q_OBJECT
//   Q_SIGNALS:
//       void baseSignal();
//   public Q_SLOTS:
//       void baseSlot();
//   };
//
//   class Derived : public Base {
//       Q_OBJECT
//   Q_SIGNALS:
//       void derivedSignal();
//   public Q_SLOTS:
//       void derivedSlot();
//   };

#include <QObject>

class Base : public QObject {
    Q_OBJECT
Q_SIGNALS:
    void baseSignal();
public Q_SLOTS:
    void baseSlot();
};

class Derived : public Base {
    Q_OBJECT
Q_SIGNALS:
    void derivedSignal();
public Q_SLOTS:
    void derivedSlot();
};

// Generated for Base:
// - Signal 0: baseSignal()
// - Slot 0: baseSlot()
// - superData: &QObject::staticMetaObject
// - staticMetaObject.d.superdata = &QObject::staticMetaObject
// - qt_metacall calls QObject::qt_metacall first
//
// Generated for Derived:
// - Signal 0: derivedSignal()
// - Slot 0: derivedSlot()
// - superData: &Base::staticMetaObject
// - staticMetaObject.d.superdata = &Base::staticMetaObject
// - qt_metacall calls Base::qt_metacall first
//
// Runtime inheritance chain (QMetaObjectPrivate::get(m)->superdata):
// Derived::staticMetaObject → Base::staticMetaObject → QObject::staticMetaObject
//
// Index offsets at runtime:
// Derived method indices (absolute):
//   0 = QObject::destroyed   (from QObject, through Base)
//   1 = QObject::deleteLater (from QObject, through Base)
//   2 = Base::baseSignal     (from Base)
//   3 = Base::baseSlot       (from Base)
//   4 = Derived::derivedSignal  (from Derived)
//   5 = Derived::derivedSlot    (from Derived)
//
// Derived methodOffset() = 4 (sum of Base::methodCount + QObject::methodCount)
// Derived enumeratorOffset() = 0
// Derived propertyOffset() = 1 (QObject::objectName)
//
// Key observations:
// - Each class only stores its OWN signals/methods/properties/enums
// - Inheritance resolved at runtime via d.superdata chain
// - methodOffset() / propertyOffset() / enumeratorOffset() computed dynamically
// - Signal indices in Connection::signal_index are relative to the emitting class
// - doActivate() uses QMetaObjectPrivate::signalOffset() to convert to absolute
// - qt_metacall chains: Derived::qt_metacall(_id) → Base::qt_metacall(_id-Base::offset)
//   → QObject::qt_metacall(_id-Base::offset-QObject::offset)
