// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include <QtCore/QVariant.h>

#include <utility>

QT_BEGIN_NAMESPACE

// ── Construction / destruction ──

QVariant::QVariant() noexcept
    : m_handle(qvar_new())
{
}

QVariant::~QVariant()
{
    if (m_handle) {
        qvar_destroy(m_handle);
        m_handle = nullptr;
    }
}

QVariant::QVariant(const QVariant &other)
    : m_handle(other.m_handle ? qvar_clone(other.m_handle) : qvar_new())
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(QVariant &&other) noexcept
    : m_handle(other.m_handle)
{
    if (!m_handle)
        m_handle = qvar_new();
    other.m_handle = qvar_new();
}

QVariant::QVariant(QMetaType type, const void *copy)
    : m_handle(qvar_from_type(type.id(), copy))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(bool value) noexcept
    : m_handle(qvar_from_type(QMetaType::Bool, &value))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(int value) noexcept
    : m_handle(qvar_from_type(QMetaType::Int, &value))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(unsigned int value) noexcept
    : m_handle(qvar_from_type(QMetaType::UInt, &value))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(qlonglong value) noexcept
    : m_handle(qvar_from_type(QMetaType::LongLong, &value))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(qulonglong value) noexcept
    : m_handle(qvar_from_type(QMetaType::ULongLong, &value))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(double value) noexcept
    : m_handle(qvar_from_type(QMetaType::Double, &value))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(float value) noexcept
    : m_handle(qvar_from_type(QMetaType::Float, &value))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(const QByteArray &bytearray) noexcept
    : m_handle(qvar_from_type(QMetaType::fromType<QByteArray>().id(), &bytearray))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant::QVariant(QByteArray &&bytearray) noexcept
    : m_handle(qvar_from_type_move(QMetaType::fromType<QByteArray>().id(), &bytearray))
{
    if (!m_handle)
        m_handle = qvar_new();
}

QVariant &QVariant::operator=(const QVariant &other)
{
    if (this != &other) {
        void *newHandle = other.m_handle ? qvar_clone(other.m_handle) : qvar_new();
        if (!newHandle)
            newHandle = qvar_new();
        if (m_handle)
            qvar_destroy(m_handle);
        m_handle = newHandle;
    }
    return *this;
}

QVariant &QVariant::operator=(QVariant &&other) noexcept
{
    if (this != &other) {
        if (m_handle)
            qvar_destroy(m_handle);
        m_handle = other.m_handle;
        if (!m_handle)
            m_handle = qvar_new();
        other.m_handle = qvar_new();
    }
    return *this;
}

QVariant QVariant::copyConstruct(QMetaType type, const void *data)
{
    void *handle = qvar_from_type(type.id(), data);
    if (!handle)
        handle = qvar_new();
    return QVariant(RawHandleTag{}, handle);
}

QVariant QVariant::moveConstruct(QMetaType type, void *data)
{
    void *handle = qvar_from_type_move(type.id(), data);
    if (!handle)
        handle = qvar_new();
    return QVariant(RawHandleTag{}, handle);
}

QT_END_NAMESPACE
