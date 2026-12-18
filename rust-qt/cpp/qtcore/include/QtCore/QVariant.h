// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QVARIANT_H
#define QVARIANT_H

// Define Qt namespace macros BEFORE any Qt headers
#ifndef QT_BEGIN_NAMESPACE
#define QT_BEGIN_NAMESPACE
#define QT_END_NAMESPACE
#define QT_CORE_EXPORT
#endif

#include <QtCore/QTRUST_EXPORT.h>
#include <QtCore/QMetaType/QMetaType.h>
#include <QtCore/QMetaType/QMetaTypeId.h>
#include <QtCore/QByteArray.h>

#include <cstddef>
#include <type_traits>
#include <utility>
#include <variant>

// Qt scalar typedefs (matching Qt's qglobal.h on LP64 / LLP64 platforms)
using qlonglong = long long;
using qulonglong = unsigned long long;
using qreal = double;

// C ABI implemented in Rust (crates/qt-core/src/qvariant_ffi.rs)
extern "C" {
QTRUST_EXPORT void *qvar_new();
QTRUST_EXPORT void *qvar_from_type(int type_id, const void *copy);
QTRUST_EXPORT void *qvar_from_type_move(int type_id, void *src);
QTRUST_EXPORT void *qvar_clone(void *handle);
QTRUST_EXPORT void qvar_destroy(void *handle);
QTRUST_EXPORT void qvar_clear(void *handle);
QTRUST_EXPORT int qvar_type_id(void *handle);
QTRUST_EXPORT const char *qvar_type_name(void *handle);
QTRUST_EXPORT int qvar_is_valid(void *handle);
QTRUST_EXPORT int qvar_is_null(void *handle);
QTRUST_EXPORT int qvar_is_detached(void *handle);
QTRUST_EXPORT void qvar_detach(void *handle);
QTRUST_EXPORT const void *qvar_const_data(void *handle);
QTRUST_EXPORT void *qvar_data(void *handle);
QTRUST_EXPORT int qvar_equals(void *lhs, void *rhs);
QTRUST_EXPORT int qvar_can_convert(void *handle, int target_type_id);
QTRUST_EXPORT int qvar_convert(void *handle, int target_type_id);
}

QT_BEGIN_NAMESPACE

/**
 * QVariant — Qt 6 compatible value container backed by Rust storage.
 *
 * All value storage and lifetime management lives in Rust. This class is a
 * thin handle wrapper around an opaque Rust-owned QVariant. Copies are deep
 * copies (each variant owns independent storage), so isDetached() is always
 * true and detach() is a no-op.
 *
 * Supported constructors and factories:
 * - default (invalid)
 * - QVariant(QMetaType, const void *copy = nullptr)
 * - bool, int, uint, qlonglong, qulonglong, float, double
 * - QByteArray (copy and move)
 * - QVariant::fromValue<T>(...) for arbitrary copyable C++ types
 *
 * Not implemented yet: QString, conversions between unrelated types,
 * toInt()/toString()/..., serialization, QVariant::Type deprecated
 * conversions, in-place construction, std::variant helpers.
 */
class QTRUST_EXPORT QVariant {
public:
    enum Type {
        Invalid = QMetaType::UnknownType,
        Bool = QMetaType::Bool,
        Int = QMetaType::Int,
        UInt = QMetaType::UInt,
        LongLong = QMetaType::LongLong,
        ULongLong = QMetaType::ULongLong,
        Double = QMetaType::Double,
        Char = QMetaType::QChar,
        Map = QMetaType::QVariantMap,
        List = QMetaType::QVariantList,
        String = QMetaType::QString,
        StringList = QMetaType::QStringList,
        ByteArray = QMetaType::QByteArray,
        BitArray = QMetaType::QBitArray,
        Date = QMetaType::QDate,
        Time = QMetaType::QTime,
        DateTime = QMetaType::QDateTime,
        Url = QMetaType::QUrl,
        Locale = QMetaType::QLocale,
        Rect = QMetaType::QRect,
        RectF = QMetaType::QRectF,
        Size = QMetaType::QSize,
        SizeF = QMetaType::QSizeF,
        Line = QMetaType::QLine,
        LineF = QMetaType::QLineF,
        Point = QMetaType::QPoint,
        PointF = QMetaType::QPointF,
        SizePolicy = QMetaType::QSizePolicy,
        UserType = QMetaType::User
    };

    QVariant() noexcept;
    ~QVariant();

    QVariant(const QVariant &other);
    QVariant(QVariant &&other) noexcept;

    explicit QVariant(QMetaType type, const void *copy = nullptr);

    // Match Qt: reject the obsolete QMetaType::Type overload so that
    // QVariant(QMetaType::Int) does not silently become an int variant.
    QVariant(QMetaType::Type) = delete;

    // QVariant::Type is deprecated in Qt 6; keep it as a thin compatibility
    // layer over the QMetaType constructor.
    explicit QVariant(Type type) : QVariant(QMetaType(static_cast<int>(type))) {}

    // Primitive value constructors (same set as Qt 6)
    QVariant(bool value) noexcept;
    QVariant(int value) noexcept;
    QVariant(unsigned int value) noexcept;
    QVariant(qlonglong value) noexcept;
    QVariant(qulonglong value) noexcept;
    QVariant(double value) noexcept;
    QVariant(float value) noexcept;

    // QByteArray (copy and move)
    QVariant(const QByteArray &bytearray) noexcept;
    QVariant(QByteArray &&bytearray) noexcept;

    // Disallow implicit pointer -> bool conversion (matches Qt)
    template <typename T,
              std::enable_if_t<
                  std::disjunction_v<std::is_pointer<T>, std::is_member_pointer<T>>,
                  bool> = false>
    QVariant(T) = delete;

    QVariant &operator=(const QVariant &other);
    QVariant &operator=(QVariant &&other) noexcept;

    void swap(QVariant &other) noexcept { std::swap(m_handle, other.m_handle); }

    // ── Type information ──
    int userType() const { return typeId(); }
    int typeId() const { return qvar_type_id(m_handle); }
    QMetaType metaType() const { return QMetaType(typeId()); }
    const char *typeName() const { return qvar_type_name(m_handle); }

    // ── State ──
    bool isValid() const { return qvar_is_valid(m_handle) != 0; }
    bool isNull() const { return qvar_is_null(m_handle) != 0; }

    void clear() { qvar_clear(m_handle); }
    void detach() { qvar_detach(m_handle); }
    bool isDetached() const { return qvar_is_detached(m_handle) != 0; }

    // ── Data access ──
    void *data() { return qvar_data(m_handle); }
    const void *constData() const { return qvar_const_data(m_handle); }
    const void *data() const { return constData(); }

    // ── Comparison ──
    bool equals(const QVariant &other) const
    {
        return qvar_equals(m_handle, other.m_handle) == 1;
    }

    friend bool operator==(const QVariant &lhs, const QVariant &rhs)
    {
        return lhs.equals(rhs);
    }

    friend bool operator!=(const QVariant &lhs, const QVariant &rhs)
    {
        return !lhs.equals(rhs);
    }

    // ── Conversion ──
    bool canConvert(QMetaType targetType) const
    {
        return qvar_can_convert(m_handle, targetType.id()) != 0;
    }

    bool canConvert(int targetTypeId) const
    {
        return qvar_can_convert(m_handle, targetTypeId) != 0;
    }

    template <typename T>
    bool canConvert() const
    {
        return canConvert(QMetaType::fromType<T>());
    }

    bool convert(QMetaType targetType)
    {
        return qvar_convert(m_handle, targetType.id()) != 0;
    }

    bool convert(int targetTypeId)
    {
        return qvar_convert(m_handle, targetTypeId) != 0;
    }

    // ── Factories ──
    static QVariant fromMetaType(QMetaType type, const void *copy = nullptr)
    {
        return QVariant(type, copy);
    }

    static QVariant copyConstruct(QMetaType type, const void *data);
    static QVariant moveConstruct(QMetaType type, void *data);

    template <typename T,
              std::enable_if_t<std::is_copy_constructible_v<T>
                                   && std::is_destructible_v<T>,
                               bool> = true>
    static QVariant fromValue(const T &value)
    {
        using U = std::remove_cv_t<T>;
        if constexpr (std::is_null_pointer_v<U>) {
            return QVariant(QMetaType::fromType<std::nullptr_t>());
        } else if constexpr (std::is_same_v<U, QVariant>) {
            return value;
        } else if constexpr (std::is_same_v<U, std::monostate>) {
            return QVariant();
        } else {
            return copyConstruct(QMetaType::fromType<U>(), std::addressof(value));
        }
    }

    template <typename T,
              std::enable_if_t<
                  !std::is_lvalue_reference_v<T>
                      && std::is_copy_constructible_v<std::remove_cv_t<std::remove_reference_t<T>>>
                      && std::is_destructible_v<std::remove_cv_t<std::remove_reference_t<T>>>,
                  bool> = true>
    static QVariant fromValue(T &&value)
    {
        using U = std::remove_cv_t<std::remove_reference_t<T>>;
        if constexpr (std::is_null_pointer_v<U>) {
            return QVariant(QMetaType::fromType<std::nullptr_t>());
        } else if constexpr (std::is_same_v<U, QVariant>) {
            return QVariant(std::forward<T>(value));
        } else if constexpr (std::is_same_v<U, std::monostate>) {
            return QVariant();
        } else if constexpr (std::is_move_constructible_v<U>
                             && !std::is_const_v<std::remove_reference_t<T>>) {
            return moveConstruct(QMetaType::fromType<U>(),
                                 const_cast<void *>(static_cast<const void *>(std::addressof(value))));
        } else {
            return copyConstruct(QMetaType::fromType<U>(), std::addressof(value));
        }
    }

    // ── Typed access (Qt 6 get_if<T>() / get<T>() API) ──

    template <typename T>
    friend T *get_if(QVariant *v) noexcept
    {
        if (!variantHoldsType<T>(v))
            return nullptr;
        return static_cast<T *>(v->data());
    }

    template <typename T>
    friend const T *get_if(const QVariant *v) noexcept
    {
        if (!variantHoldsType<T>(v))
            return nullptr;
        return static_cast<const T *>(v->constData());
    }

    template <typename T>
    friend T &get(QVariant &v)
    {
        return *static_cast<T *>(v.data());
    }

    template <typename T>
    friend const T &get(const QVariant &v)
    {
        return *static_cast<const T *>(v.constData());
    }

    template <typename T>
    friend T &&get(QVariant &&v)
    {
        return std::move(*static_cast<T *>(v.data()));
    }

    template <typename T>
    friend const T &&get(const QVariant &&v)
    {
        return std::move(*static_cast<const T *>(v.constData()));
    }

    template <typename T>
    T value() const &
    {
        using U = std::remove_cv_t<T>;
        if constexpr (std::is_same_v<U, QVariant>) {
            return *this;
        } else {
            if (variantHoldsType<T>(this))
                return *static_cast<const T *>(this->constData());
            return T{};
        }
    }

    template <typename T>
    T value() &&
    {
        using U = std::remove_cv_t<T>;
        if constexpr (std::is_same_v<U, QVariant>) {
            return std::move(*this);
        } else {
            if (variantHoldsType<T>(this)) {
                if constexpr (std::is_move_constructible_v<T>)
                    return std::move(*static_cast<T *>(this->data()));
                else
                    return *static_cast<T *>(this->data());
            }
            return T{};
        }
    }

    template <typename T,
              std::enable_if_t<!std::is_same_v<std::decay_t<T>, QVariant>, bool> = true>
    void setValue(T &&value)
    {
        *this = fromValue<std::decay_t<T>>(std::forward<T>(value));
    }

    void setValue(const QVariant &value) { *this = value; }
    void setValue(QVariant &&value) { *this = std::move(value); }

private:
    struct RawHandleTag {};

    QVariant(RawHandleTag, void *handle) noexcept : m_handle(handle) {}

    template <typename T>
    static bool variantHoldsType(const QVariant *v) noexcept
    {
        if (!v || !v->m_handle)
            return false;
        const int variantId = qvar_type_id(v->m_handle);
        if (variantId == 0)
            return false;
        using U = std::remove_cv_t<T>;
        if constexpr (std::is_pointer_v<U>) {
            using Pointee = std::remove_const_t<std::remove_pointer_t<U>>;
            if constexpr (!std::is_same_v<U, Pointee *>)
                return variantId == QMetaType::fromType<Pointee *>().id();
        }
        return variantId == QMetaType::fromType<U>().id();
    }

    void *m_handle;
};

inline void swap(QVariant &value1, QVariant &value2) noexcept
{
    value1.swap(value2);
}

template <typename T>
inline T qvariant_cast(const QVariant &value)
{
    return value.template value<T>();
}

template <typename T>
inline T qvariant_cast(QVariant &&value)
{
    return std::move(value).template value<T>();
}

QT_END_NAMESPACE

#endif // QVARIANT_H
