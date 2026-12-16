// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QMETATYPE_H
#define QMETATYPE_H

// Define Qt namespace macros BEFORE any Qt headers
#ifndef QT_BEGIN_NAMESPACE
#define QT_BEGIN_NAMESPACE
#define QT_END_NAMESPACE
#define QT_CORE_EXPORT
#define Q_DECLARE_METATYPE(TYPE)
#endif

#include <QtCore/QMetaType/QMetaTypeId.h>
#include <QtCore/QMetaType/qmt_registry.h>
#include <cstring>
#include <type_traits>
#include <utility>

QT_BEGIN_NAMESPACE

class QMetaType {
public:
    // ── Type enum ──
    enum Type {
        UnknownType = 0, Bool = 1, Int = 2, UInt = 3,
        LongLong = 4, ULongLong = 5, Double = 6, QChar = 7,
        QVariantMap = 8, QVariantList = 9, QString = 10, QStringList = 11,
        QByteArray = 12, QBitArray = 13, QDate = 14, QTime = 15,
        QDateTime = 16, QUrl = 17, QLocale = 18, QRect = 19,
        QRectF = 20, QSize = 21, QSizeF = 22, QLine = 23,
        QLineF = 24, QPoint = 25, QPointF = 26, QVarLengthArray = 27,
        QVariantHash = 28, QEasingCurve = 29, QUuid = 30, VoidStar = 31,
        Long = 32, Short = 33, Char = 34, ULong = 35,
        UShort = 36, UChar = 37, Float = 38, QObjectStar = 39,
        SChar = 40, QVariant = 41, QModelIndex = 42, Void = 43,
        QRegularExpression = 44, QJsonValue = 45, QJsonObject = 46,
        QJsonArray = 47, QJsonDocument = 48, QByteArrayList = 49,
        QPersistentModelIndex = 50, Nullptr = 51, QCborSimpleType = 52,
        QCborValue = 53, QCborArray = 54, QCborMap = 55, Char16 = 56,
        Char32 = 57, QVariantPair = 58, Float16 = 63,
        FirstCoreType = Bool, LastCoreType = Float16,
        FirstGuiType = 0x1000, LastGuiType = 0x1017,
        FirstWidgetsType = 0x2000, LastWidgetsType = 0x2000,
        HighestInternalId = LastWidgetsType,
        User = 65536
    };

    // ── TypeFlag enum ──
    enum TypeFlag : uint16_t {
        NeedsConstruction       = 0x0001,
        NeedsDestruction        = 0x0002,
        RelocatableType         = 0x0004,
        PointerToQObject        = 0x0008,
        IsEnumeration           = 0x0010,
        SharedPointerToQObject  = 0x0020,
        WeakPointerToQObject    = 0x0040,
        TrackingPointerToQObject= 0x0080,
        IsUnsignedEnumeration   = 0x0100,
        IsGadget                = 0x0200,
        PointerToGadget         = 0x0400,
        IsPointer               = 0x0800,
        IsQmlList               = 0x1000,
        IsConst                 = 0x2000,
        NeedsCopyConstruction   = 0x4000,
        NeedsMoveConstruction   = 0x8000,
    };

    // ── TypeFlags (opaque alias) ──
    struct TypeFlags {
        uint16_t value;
        constexpr TypeFlags() noexcept : value(0) {}
        explicit constexpr TypeFlags(uint16_t v) noexcept : value(v) {}
        constexpr bool testFlag(uint16_t f) const noexcept { return (value & f) != 0; }
    };

    // ── Construction ──
    constexpr QMetaType() noexcept : m_typeId(0) {}
    explicit constexpr QMetaType(int type) noexcept : m_typeId(type) {}
    QMetaType(const QMetaType &) noexcept = default;
    QMetaType(QMetaType &&) noexcept = default;
    ~QMetaType() = default;
    QMetaType &operator=(const QMetaType &) noexcept = default;
    QMetaType &operator=(QMetaType &&) noexcept = default;
    bool operator==(const QMetaType &o) const noexcept { return m_typeId == o.m_typeId; }
    bool operator!=(const QMetaType &o) const noexcept { return m_typeId != o.m_typeId; }

    // ── Type queries ──
    constexpr bool isValid() const noexcept { return m_typeId != 0; }
    bool isRegistered() const noexcept;
    void registerType() const;
    int id() const { return m_typeId; }
    int rawId() const { return m_typeId; }
    constexpr qsizetype sizeOf() const noexcept { return m_typeId ? qmt_size_of(m_typeId) : 0; }
    constexpr qsizetype alignOf() const noexcept { return m_typeId ? qmt_align_of(m_typeId) : 0; }
    constexpr TypeFlags flags() const noexcept { return TypeFlags(qmt_type_flags(m_typeId)); }
    constexpr const char *name() const noexcept {
        if (!m_typeId) return "unknown";
        const char *n = qmt_type_name(m_typeId);
        return n ? n : "unknown";
    }

    // ── Value operations ──
    void *create(const void *copy = nullptr) const;
    void destroy(void *data) const;
    void *construct(void *where, const void *copy = nullptr) const;
    void destruct(void *data) const;
    bool equals(const void *lhs, const void *rhs) const;

    // ── Capability queries ──
    bool isDefaultConstructible() const noexcept;
    bool isCopyConstructible() const noexcept;
    bool isMoveConstructible() const noexcept;
    bool isDestructible() const noexcept;
    bool isEqualityComparable() const;

    // ── Static methods ──
    static bool isRegistered(int type) { return qmt_is_registered(type) != 0; }
    template <typename T> static QMetaType fromType();
    static QMetaType fromName(const char *name) { return QMetaType(qmt_from_name(name)); }
    constexpr int typeId() const noexcept { return m_typeId; }

private:
    int m_typeId;
};

Q_DECLARE_METATYPE(QMetaType)

// ── Note: qMetaTypeId<T>() specializations and qRegisterMetaType<T>() 
//     are defined in QMetaTypeId.h (included above) ──

#define Q_DECLARE_METATYPE_CUSTOM(TYPE)                                       \
    QT_BEGIN_NAMESPACE                                                         \
    template <>                                                                \
    struct QtPrivate::QMetaTypeId2<TYPE>                                       \
    {                                                                          \
        enum { Defined = 1, IsBuiltIn = false };                               \
        static int qt_metatype_id()                                            \
        {                                                                      \
            QMTI_MUTABLE static int s_id = 0;                                 \
            if (s_id == 0) {                                                   \
                s_id = qRegisterMetaType<TYPE>(#TYPE);                         \
            }                                                                  \
            return s_id;                                                       \
        }                                                                      \
    };                                                                         \
    QT_END_NAMESPACE

QT_END_NAMESPACE

#endif // QMETATYPE_H
