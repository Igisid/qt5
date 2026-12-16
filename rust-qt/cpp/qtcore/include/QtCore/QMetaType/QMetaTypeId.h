// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QMETATYPE_ID_H
#define QMETATYPE_ID_H

#include <QtCore/QMetaType/qmt_type_ops.h>
#include <QtCore/QMetaType/qmt_registry.h>
#include <cstring>
#include <new>
#include <type_traits>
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

// ── TypeOperations — Template adapter for C++ types ──

template <typename T>
struct TypeOperations {
    static void defaultConstruct(const void *opaqueOps, void *where) noexcept {
        (void)opaqueOps;
        ::new (where) T();
    }

    static void copyConstruct(const void *opaqueOps, void *where, const void *copy) noexcept {
        (void)opaqueOps;
        ::new (where) T(*static_cast<const T *>(copy));
    }

    static void moveConstruct(const void *opaqueOps, void *where, void *copy) noexcept {
        (void)opaqueOps;
        ::new (where) T(std::move(*static_cast<T *>(copy)));
    }

    static void destroy(const void *opaqueOps, void *where) noexcept {
        (void)opaqueOps;
        static_cast<T *>(where)->~T();
    }

    static void compareEquality(const void *opaqueOps, const void *lhs, const void *rhs, int *result) noexcept {
        (void)opaqueOps;
        try {
            *result = (*static_cast<const T *>(lhs) == *static_cast<const T *>(rhs)) ? 1 : 0;
        } catch (...) {
            *result = -1;
        }
    }

    static constexpr bool needsConstruction = !std::is_trivially_default_constructible_v<T>;
    static constexpr bool needsDestruction = !std::is_trivially_destructible_v<T>;
    static constexpr bool needsCopyConstruction = !std::is_trivially_copy_constructible_v<T>;
    static constexpr bool needsMoveConstruction = !std::is_trivially_move_constructible_v<T>;
    static constexpr bool isRelocatable = std::is_trivially_copyable_v<T>;
};

// ── createTypeOperations — Static QmtTypeOperations for type T ──

template <typename T>
inline const QmtTypeOperations *createTypeOperations() {
    static QmtTypeOperations ops = []() -> QmtTypeOperations {
        QmtTypeOperations o{};
        std::memset(&o, 0, sizeof(o));
        o.size = static_cast<uint>(sizeof(T));
        o.alignment = static_cast<ushort>(std::alignment_of_v<T>);

        if (TypeOperations<T>::needsConstruction)
            o.flags |= static_cast<uint>(QmtTypeFlag::NeedsConstruction);
        if (TypeOperations<T>::needsDestruction)
            o.flags |= static_cast<uint>(QmtTypeFlag::NeedsDestruction);
        if (TypeOperations<T>::needsCopyConstruction)
            o.flags |= static_cast<uint>(QmtTypeFlag::NeedsCopyConstruction);
        if (TypeOperations<T>::needsMoveConstruction)
            o.flags |= static_cast<uint>(QmtTypeFlag::NeedsMoveConstruction);
        if (TypeOperations<T>::isRelocatable)
            o.flags |= static_cast<uint>(QmtTypeFlag::RelocatableType);

        o.default_constructor = reinterpret_cast<void (*)(const QmtTypeOperations *, void *)>(&TypeOperations<T>::defaultConstruct);
        o.copy_constructor = reinterpret_cast<void (*)(const QmtTypeOperations *, void *, const void *)>(&TypeOperations<T>::copyConstruct);
        o.move_constructor = reinterpret_cast<void (*)(const QmtTypeOperations *, void *, void *)>(&TypeOperations<T>::moveConstruct);
        o.destructor = reinterpret_cast<void (*)(const QmtTypeOperations *, void *)>(&TypeOperations<T>::destroy);
        o.compare_equality = reinterpret_cast<void (*)(const QmtTypeOperations *, const void *, const void *, int *)>(&TypeOperations<T>::compareEquality);

        return o;
    }();
    return &ops;
}

// ── qRegisterMetatype — Register a C++ type with the Rust registry ──

template <typename T>
inline int qRegisterMetaType(const char *nameOverride = nullptr) {
    using Decayed = std::decay_t<T>;
    // Check completeness via sizeof in a dependent context
    static_assert(sizeof(T) > 0, "QMetaType: incomplete type");
    static_assert(!std::is_void_v<Decayed>, "QMetaType: cannot register void");
    static_assert(!std::is_reference_v<Decayed>, "QMetaType: no references");

    const char *name = nameOverride;
    if (!name) name = "unknown_type";

    const QmtTypeOperations *ops = createTypeOperations<Decayed>();
    return qmt_register_type(name, ops);
}

// ── qMetaTypeId<T>() — Built-in type IDs ──

template <typename T>
inline int qMetaTypeId() { return 0; }

template <> inline int qMetaTypeId<bool>() { return 1; }
template <> inline int qMetaTypeId<int>() { return 2; }
template <> inline int qMetaTypeId<unsigned int>() { return 3; }
template <> inline int qMetaTypeId<long long>() { return 4; }
template <> inline int qMetaTypeId<unsigned long long>() { return 5; }
template <> inline int qMetaTypeId<double>() { return 6; }
template <> inline int qMetaTypeId<float>() { return 38; }
template <> inline int qMetaTypeId<char>() { return 34; }
template <> inline int qMetaTypeId<short>() { return 33; }
template <> inline int qMetaTypeId<signed char>() { return 40; }
template <> inline int qMetaTypeId<unsigned char>() { return 37; }
template <> inline int qMetaTypeId<unsigned long>() { return 35; }
template <> inline int qMetaTypeId<unsigned short>() { return 36; }
template <> inline int qMetaTypeId<void *>() { return 31; }
template <> inline int qMetaTypeId<std::nullptr_t>() { return 51; }
template <> inline int qMetaTypeId<char16_t>() { return 56; }
template <> inline int qMetaTypeId<char32_t>() { return 57; }

} // namespace QtPrivate

QT_END_NAMESPACE

#endif // QMETATYPE_ID_H
