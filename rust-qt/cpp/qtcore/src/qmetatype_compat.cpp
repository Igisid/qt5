// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include <QtCore/QMetaType/QMetaType.h>

// Force initialization of the Rust registry when this library is loaded
namespace {
    struct RegistryInitializer {
        RegistryInitializer() {
            qmt_init_registry();
        }
    } g_registryInitializer;
}

// Helper: check if type ID is valid
static inline bool isValidTypeId(int typeId) noexcept {
    return typeId != 0; // UnknownType = 0
}

QT_BEGIN_NAMESPACE

// ── QMetaType member implementations ──

bool QMetaType::isRegistered() const noexcept {
    if (m_typeId == 0) return false;
    return qmt_is_registered(m_typeId) != 0;
}

void QMetaType::registerType() const {
    (void)this;
}

void *QMetaType::create(const void *copy) const {
    if (m_typeId == 0) return nullptr;
    return qmt_create(m_typeId, copy);
}

void QMetaType::destroy(void *data) const {
    if (m_typeId == 0 || !data) return;
    qmt_destruct(m_typeId, data);
}

void *QMetaType::construct(void *where, const void *copy) const {
    if (m_typeId == 0 || !where) return nullptr;
    return qmt_construct(where, m_typeId, copy);
}

void QMetaType::destruct(void *data) const {
    if (m_typeId == 0 || !data) return;
    qmt_destruct(m_typeId, data);
}

bool QMetaType::equals(const void *lhs, const void *rhs) const {
    if (m_typeId == 0 || !lhs || !rhs) return false;
    return qmt_equals(m_typeId, lhs, rhs) == 1;
}

bool QMetaType::isDefaultConstructible() const noexcept {
    if (m_typeId == 0) return false;
    return qmt_is_default_constructible(m_typeId) != 0;
}

bool QMetaType::isCopyConstructible() const noexcept {
    if (m_typeId == 0) return false;
    return qmt_is_copy_constructible(m_typeId) != 0;
}

bool QMetaType::isMoveConstructible() const noexcept {
    if (m_typeId == 0) return false;
    return qmt_is_move_constructible(m_typeId) != 0;
}

bool QMetaType::isDestructible() const noexcept {
    if (m_typeId == 0) return false;
    return qmt_is_destructible(m_typeId) != 0;
}

bool QMetaType::isEqualityComparable() const {
    if (m_typeId == 0) return false;
    return qmt_is_equality_comparable(m_typeId) != 0;
}

// ── fromType<T> implementation ──

template <typename T>
QMetaType QMetaType::fromType() {
    return QMetaType(qMetaTypeId<T>());
}

// Explicit instantiations for common types
template QMetaType QMetaType::fromType<int>();
template QMetaType QMetaType::fromType<bool>();
template QMetaType QMetaType::fromType<double>();

QT_END_NAMESPACE
