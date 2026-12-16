// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QMETATYPE_ID_H
#define QMETATYPE_ID_H

#include <QtCore/QMetaType/qmt_type_ops.h>
#include <QtCore/QMetaType/qmt_registry.h>
#include <QtCore/QByteArray.h>

#include <cstring>
#include <new>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>

// Minimal Qt namespace macros for standalone compilation
#ifndef QT_BEGIN_NAMESPACE
#define QT_BEGIN_NAMESPACE
#define QT_END_NAMESPACE
#endif

#ifndef QMTI_MUTABLE
#define QMTI_MUTABLE
#endif

QT_BEGIN_NAMESPACE

namespace QtPrivate {

// ── Trait helpers ──

template <typename T, typename = void>
struct HasEqualityOperator : std::false_type {};

template <typename T>
struct HasEqualityOperator<
    T,
    std::void_t<decltype(std::declval<const T &>() == std::declval<const T &>())>>
    : std::bool_constant<std::is_convertible_v<
          decltype(std::declval<const T &>() == std::declval<const T &>()), bool>> {};

template <typename T, bool = std::is_enum_v<T>>
struct IsUnsignedEnumeration : std::false_type {};

template <typename T>
struct IsUnsignedEnumeration<T, true>
    : std::bool_constant<!std::is_signed_v<std::underlying_type_t<T>>> {};

template <typename T>
struct IsPointerType : std::bool_constant<std::is_pointer_v<T>> {};

// ── Pretty type name (used for automatic registration of custom types) ──

template <typename T>
inline std::string rawTypeName()
{
#if defined(__clang__) || defined(__GNUC__)
    const std::string pretty = __PRETTY_FUNCTION__;
    const std::string marker = "T = ";
    const auto start_pos = pretty.find(marker);
    if (start_pos != std::string::npos) {
        const auto begin = start_pos + marker.size();
        std::string::size_type end = pretty.find_first_of(";]", begin);
        if (end == std::string::npos)
            end = pretty.size();
        std::string name = pretty.substr(begin, end - begin);
        // Trim trailing/leading whitespace.
        while (!name.empty() && (name.back() == ' ' || name.back() == '\t'))
            name.pop_back();
        while (!name.empty() && (name.front() == ' ' || name.front() == '\t'))
            name.erase(name.begin());
        if (!name.empty())
            return name;
    }
#elif defined(_MSC_VER)
    const std::string sig = __FUNCSIG__;
    const std::string marker = "rawTypeName<";
    const auto start_pos = sig.find(marker);
    if (start_pos != std::string::npos) {
        const auto begin = start_pos + marker.size();
        const auto end = sig.find(">(void)", begin);
        if (end != std::string::npos) {
            std::string name = sig.substr(begin, end - begin);
            if (!name.empty())
                return name;
        }
    }
#endif
    return typeid(T).name();
}

template <typename T>
inline const char *typeNameForRegistration()
{
    using Decayed = std::decay_t<T>;
    static const std::string name = rawTypeName<Decayed>();
    return name.c_str();
}

// ── TypeOperations — Template adapter for C++ types ──
//
// Callbacks are noexcept. If a user type's constructor/assignment actually
// throws, std::terminate is called before any exception can cross the Rust
// FFI boundary (see QMETATYPE_IMPLEMENTATION.md). Equality comparison is
// guarded with try/catch and reports failure through the result out-parameter.

template <typename T>
struct TypeOperations {
    static void defaultConstruct(const QmtTypeOperations *, void *where) noexcept {
        ::new (where) T();
    }

    static void copyConstruct(const QmtTypeOperations *, void *where, const void *copy) noexcept {
        ::new (where) T(*static_cast<const T *>(copy));
    }

    static void moveConstruct(const QmtTypeOperations *, void *where, void *copy) noexcept {
        ::new (where) T(std::move(*static_cast<T *>(copy)));
    }

    static void destroy(const QmtTypeOperations *, void *where) noexcept {
        static_cast<T *>(where)->~T();
    }

    static void compareEquality(const QmtTypeOperations *, const void *lhs, const void *rhs,
                                int *result) noexcept {
        try {
            *result = (*static_cast<const T *>(lhs) == *static_cast<const T *>(rhs)) ? 1 : 0;
        } catch (...) {
            *result = -1;
        }
    }

    static constexpr bool isDefaultConstructible = std::is_default_constructible_v<T>;
    static constexpr bool isCopyConstructible = std::is_copy_constructible_v<T>;
    static constexpr bool isMoveConstructible = std::is_move_constructible_v<T>;
    static constexpr bool isDestructible = std::is_destructible_v<T>;
    static constexpr bool isEqualityComparable = HasEqualityOperator<T>::value;

    static constexpr bool isTriviallyDefaultConstructible =
        std::is_trivially_default_constructible_v<T>;
    static constexpr bool isTriviallyCopyConstructible =
        std::is_trivially_copy_constructible_v<T>;
    static constexpr bool isTriviallyMoveConstructible =
        std::is_trivially_move_constructible_v<T>;
    static constexpr bool isTriviallyDestructible = std::is_trivially_destructible_v<T>;

    static constexpr bool needsConstruction = !isTriviallyDefaultConstructible;
    static constexpr bool needsDestruction = !isTriviallyDestructible;
    static constexpr bool needsCopyConstruction = !isTriviallyCopyConstructible;
    static constexpr bool needsMoveConstruction = !isTriviallyMoveConstructible;
    static constexpr bool isRelocatable = std::is_trivially_copyable_v<T>;
    static constexpr bool isEnumeration = std::is_enum_v<T>;
    static constexpr bool isUnsignedEnumeration = IsUnsignedEnumeration<T>::value;
};

// ── createTypeOperations — Static QmtTypeOperations for type T ──

template <typename T>
inline const QmtTypeOperations *createTypeOperations() {
    static const QmtTypeOperations ops = []() -> QmtTypeOperations {
        QmtTypeOperations o{};

        o.size = static_cast<uint>(sizeof(T));
        o.alignment = static_cast<ushort>(std::alignment_of_v<T>);

        if constexpr (TypeOperations<T>::isRelocatable)
            o.flags |= static_cast<uint>(QmtTypeFlag::RelocatableType);
        if constexpr (TypeOperations<T>::needsConstruction)
            o.flags |= static_cast<uint>(QmtTypeFlag::NeedsConstruction);
        if constexpr (TypeOperations<T>::needsDestruction)
            o.flags |= static_cast<uint>(QmtTypeFlag::NeedsDestruction);
        if constexpr (TypeOperations<T>::needsCopyConstruction)
            o.flags |= static_cast<uint>(QmtTypeFlag::NeedsCopyConstruction);
        if constexpr (TypeOperations<T>::needsMoveConstruction)
            o.flags |= static_cast<uint>(QmtTypeFlag::NeedsMoveConstruction);
        if constexpr (IsPointerType<T>::value)
            o.flags |= static_cast<uint>(QmtTypeFlag::IsPointer);
        if constexpr (TypeOperations<T>::isEnumeration)
            o.flags |= static_cast<uint>(QmtTypeFlag::IsEnumeration);
        if constexpr (TypeOperations<T>::isUnsignedEnumeration)
            o.flags |= static_cast<uint>(QmtTypeFlag::IsUnsignedEnumeration);

        // Only install callbacks for operations which are not trivial:
        // Rust falls back to bytewise zero-init / copy for trivial operations,
        // and only invokes a destructor callback when one is present.
        if constexpr (TypeOperations<T>::isDefaultConstructible
                      && !TypeOperations<T>::isTriviallyDefaultConstructible)
            o.default_constructor = &TypeOperations<T>::defaultConstruct;
        if constexpr (TypeOperations<T>::isCopyConstructible
                      && !TypeOperations<T>::isTriviallyCopyConstructible)
            o.copy_constructor = &TypeOperations<T>::copyConstruct;
        if constexpr (TypeOperations<T>::isMoveConstructible
                      && !TypeOperations<T>::isTriviallyMoveConstructible)
            o.move_constructor = &TypeOperations<T>::moveConstruct;
        if constexpr (TypeOperations<T>::isDestructible
                      && !TypeOperations<T>::isTriviallyDestructible)
            o.destructor = &TypeOperations<T>::destroy;
        if constexpr (TypeOperations<T>::isEqualityComparable)
            o.compare_equality = &TypeOperations<T>::compareEquality;

        return o;
    }();
    return &ops;
}

// ── Built-in type ID mapping ──

template <typename T>
struct BuiltinTypeId {
    static constexpr int value = 0;
};

#define QMT_DECLARE_BUILTIN_TYPE_ID(Type, Id) \
    template <> struct BuiltinTypeId<Type> { static constexpr int value = (Id); };

QMT_DECLARE_BUILTIN_TYPE_ID(bool, 1)
QMT_DECLARE_BUILTIN_TYPE_ID(int, 2)
QMT_DECLARE_BUILTIN_TYPE_ID(unsigned int, 3)
QMT_DECLARE_BUILTIN_TYPE_ID(long long, 4)
QMT_DECLARE_BUILTIN_TYPE_ID(unsigned long long, 5)
QMT_DECLARE_BUILTIN_TYPE_ID(double, 6)
QMT_DECLARE_BUILTIN_TYPE_ID(float, 38)
QMT_DECLARE_BUILTIN_TYPE_ID(char, 34)
QMT_DECLARE_BUILTIN_TYPE_ID(short, 33)
QMT_DECLARE_BUILTIN_TYPE_ID(unsigned short, 36)
QMT_DECLARE_BUILTIN_TYPE_ID(signed char, 40)
QMT_DECLARE_BUILTIN_TYPE_ID(unsigned char, 37)
QMT_DECLARE_BUILTIN_TYPE_ID(long, 32)
QMT_DECLARE_BUILTIN_TYPE_ID(unsigned long, 35)
QMT_DECLARE_BUILTIN_TYPE_ID(void *, 31)
QMT_DECLARE_BUILTIN_TYPE_ID(std::nullptr_t, 51)
QMT_DECLARE_BUILTIN_TYPE_ID(char16_t, 56)
QMT_DECLARE_BUILTIN_TYPE_ID(char32_t, 57)

#undef QMT_DECLARE_BUILTIN_TYPE_ID

// ── qRegisterMetaType implementation ──

template <typename T>
inline int qRegisterMetaTypeImpl(const char *nameOverride) {
    using Decayed = std::decay_t<T>;
    static_assert(!std::is_void_v<Decayed>, "QMetaType: cannot register void");
    static_assert(!std::is_reference_v<T>, "QMetaType: no reference types");
    static_assert(!std::is_array_v<Decayed>, "QMetaType: no array types");

    constexpr int builtinId = BuiltinTypeId<Decayed>::value;
    if constexpr (builtinId != 0) {
        (void)nameOverride;
        return builtinId;
    } else {
        const char *name = nameOverride;
        if (!name || !*name)
            name = typeNameForRegistration<Decayed>();
        const QmtTypeOperations *ops = createTypeOperations<Decayed>();
        return qmt_register_type(name, ops);
    }
}

} // namespace QtPrivate

// ── QMetaTypeId<T> — public specialization point (Q_DECLARE_METATYPE) ──

template <typename T>
struct QMetaTypeId {
    enum { Defined = 0 };
};

// ── QMetaTypeId2 — registry identity for a C++ type ──

template <typename T>
struct QMetaTypeId2 {
    enum {
        Defined = 1,
        IsBuiltIn = false,
        MetaType = 0
    };
    static int qt_metatype_id()
    {
        using Decayed = std::decay_t<T>;
        if constexpr (QMetaTypeId<Decayed>::Defined) {
            return QMetaTypeId<Decayed>::qt_metatype_id();
        } else {
            // Lazy automatic registration for arbitrary C++ types.
            static int s_id = QtPrivate::qRegisterMetaTypeImpl<Decayed>(nullptr);
            return s_id;
        }
    }
};

template <typename T>
struct QMetaTypeId2<const T &> : QMetaTypeId2<T> {};

template <typename T>
struct QMetaTypeId2<T &> {
    enum { Defined = 0, IsBuiltIn = false, MetaType = 0 };
    static int qt_metatype_id() { return 0; }
};

#define QMT_SPECIALIZE_BUILTIN_TYPE_ID(Type, Id) \
    template <> struct QMetaTypeId2<Type> { \
        enum { Defined = 1, IsBuiltIn = true, MetaType = (Id) }; \
        static int qt_metatype_id() { return (Id); } \
    };

QMT_SPECIALIZE_BUILTIN_TYPE_ID(bool, 1)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(int, 2)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(unsigned int, 3)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(long long, 4)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(unsigned long long, 5)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(double, 6)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(float, 38)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(char, 34)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(short, 33)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(unsigned short, 36)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(signed char, 40)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(unsigned char, 37)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(long, 32)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(unsigned long, 35)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(void *, 31)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(std::nullptr_t, 51)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(char16_t, 56)
QMT_SPECIALIZE_BUILTIN_TYPE_ID(char32_t, 57)

#undef QMT_SPECIALIZE_BUILTIN_TYPE_ID

// QByteArray is a built-in Core type (ID 12), but its C++ wrapper is not
// trivially copyable. Its TypeOperations therefore have to be attached to the
// Rust built-in descriptor before first use.
template <>
struct QMetaTypeId2<QByteArray> {
    enum {
        Defined = 1,
        IsBuiltIn = true,
        MetaType = 12
    };
    static int qt_metatype_id()
    {
        static int s_id = QtPrivate::qRegisterMetaTypeImpl<QByteArray>("QByteArray");
        return s_id;
    }
};

// ── Public qMetaTypeId<T>() / qRegisterMetaType<T>() ──

template <typename T>
inline int qMetaTypeId()
{
    return QMetaTypeId2<std::decay_t<T>>::qt_metatype_id();
}

template <typename T>
inline int qRegisterMetaType(const char *nameOverride = nullptr)
{
    using Decayed = std::decay_t<T>;
    static_assert(!std::is_void_v<Decayed>, "QMetaType: cannot register void");
    static_assert(!std::is_reference_v<T>, "QMetaType: no reference types");
    static_assert(!std::is_array_v<Decayed>, "QMetaType: no array types");

    constexpr int builtinId = QtPrivate::BuiltinTypeId<Decayed>::value;
    if constexpr (builtinId != 0) {
        (void)nameOverride;
        return builtinId;
    } else {
        const char *name = nameOverride;
        if (!name || !*name)
            name = QtPrivate::typeNameForRegistration<Decayed>();
        const QmtTypeOperations *ops = QtPrivate::createTypeOperations<Decayed>();
        return qmt_register_type(name, ops);
    }
}

QT_END_NAMESPACE

// ── Q_DECLARE_METATYPE macros ──

#ifndef Q_DECLARE_METATYPE_CUSTOM
#define Q_DECLARE_METATYPE_CUSTOM(TYPE)                                       \
    template <>                                                                \
    struct QMetaTypeId<TYPE>                                                   \
    {                                                                          \
        enum { Defined = 1 };                                                  \
        static int qt_metatype_id()                                            \
        {                                                                      \
            return QtPrivate::qRegisterMetaTypeImpl<TYPE>(#TYPE);              \
        }                                                                      \
    };
#endif

#ifndef Q_DECLARE_METATYPE
#define Q_DECLARE_METATYPE(TYPE) Q_DECLARE_METATYPE_CUSTOM(TYPE)
#endif

#endif // QMETATYPE_ID_H
