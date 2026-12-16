// Example 5: Class with Q_ENUM
// Source:
//   class EnumObject : public QObject {
//       Q_OBJECT
//       Q_PROPERTY(Status status READ status WRITE setStatus NOTIFY statusChanged)
//   public:
//       enum Status { Idle, Running, Stopped, Error };
//       Q_ENUM(Status)
//       Status status() const;
//       void setStatus(Status);
//   Q_SIGNALS:
//       void statusChanged(Status);
//   private:
//       Status m_status = Idle;
//   };

#include <QObject>

class EnumObject : public QObject {
    Q_OBJECT
    Q_PROPERTY(Status status READ status WRITE setStatus NOTIFY statusChanged)
public:
    enum Status { Idle, Running, Stopped, Error };
    Q_ENUM(Status)
    explicit EnumObject(QObject *parent = nullptr) : QObject(parent) {}
    Status status() const;
    void setStatus(Status s);
Q_SIGNALS:
    void statusChanged(Status);
private:
    Status m_status = Idle;
};

// Generated structure (simplified):
//
// template <> constexpr inline auto EnumObject::qt_create_metaobjectdata<...>()
// {
//     QtMocHelpers::StringRefStorage qt_stringData {
//         "EnumObject",
//         "status",
//         "Idle",
//         "Running",
//         "Stopped",
//         "Error",
//         "setStatus",
//         "statusChanged"
//     };
//
//     // Enums array:
//     //   Enum 0: Status
//     //     nameOffset=0("EnumObject" scope)
//     //     aliasOffset=1("status")
//     //     flags=0 (not a flag, not scoped)
//     //     keyCount=4
//     //     data: {(nameIdx=2("Idle"), val=0), (nameIdx=3("Running"), val=1),
//     //            (nameIdx=4("Stopped"), val=2), (nameIdx=5("Error"), val=3)}
//     //     metatype: QMetaType for EnumObject::Status
//
//     return QtMocHelpers::metaObjectData<EnumObject, void>(
//         QMC::MetaObjectFlag{}, qt_stringData,
//         qt_methods, qt_properties, qt_enums
//     );
// }
//
// const char *EnumObject::statusValueToKey(Status s)
// {
//     switch (s) {
//     case Idle: return "Idle";
//     case Running: return "Running";
//     case Stopped: return "Stopped";
//     case Error: return "Error";
//     default: return nullptr;
//     }
// }
//
// Key observations:
// - Q_ENUM registers both string representation AND value
// - enum string names come from the enum identifier literals
// - Values are stored as raw integers in the enum data payload
// - The enum's enclosing scope name is used (EnumObject::Status -> "Status")
// - QMetaEnum::keyToValue() and valueToKey() use the embedded string table
// - For Q_FLAG, the flags field is set to EnumIsFlag
// - For scoped enums (enum class), the EnumIsScoped flag is set
