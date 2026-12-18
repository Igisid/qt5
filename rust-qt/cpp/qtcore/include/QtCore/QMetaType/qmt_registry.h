// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QMT_REGISTRY_H
#define QMT_REGISTRY_H

#include <QtCore/QTRUST_EXPORT.h>
#include <QtCore/QMetaType/qmt_type_ops.h>
#include <cstddef>

QT_BEGIN_NAMESPACE

#ifdef __cplusplus
extern "C" {
#endif

/// Initialize the global type registry.
QTRUST_EXPORT void qmt_init_registry(void);

/// Opaque descriptor handle.
struct QmtDescriptor;

/// Get type descriptor by ID.
QTRUST_EXPORT const struct QmtDescriptor *qmt_descriptor(int type_id);

/// Get type name string by ID.
QTRUST_EXPORT const char *qmt_type_name(int type_id);

/// Get type size.
QTRUST_EXPORT size_t qmt_size_of(int type_id);

/// Get type alignment.
QTRUST_EXPORT size_t qmt_align_of(int type_id);

/// Get type flags.
QTRUST_EXPORT uint qmt_type_flags(int type_id);

/// Check if registered.
QTRUST_EXPORT int qmt_is_registered(int type_id);

/// Find type by name.
QTRUST_EXPORT int qmt_from_name(const char *name);

/// Register custom type.
QTRUST_EXPORT int qmt_register_type(const char *name, const struct QmtTypeOperations *operations);

/// Unregister type.
QTRUST_EXPORT int qmt_unregister_type(int type_id);

/// Get operations handle.
QTRUST_EXPORT const void *qmt_get_type_operations(int type_id);

/// Create a value.
QTRUST_EXPORT void *qmt_create(int type_id, const void *copy);

/// Destroy a value.
QTRUST_EXPORT void qmt_destroy(int type_id, void *data);

/// Construct in pre-allocated storage.
QTRUST_EXPORT void *qmt_construct(void *where, int type_id, const void *copy);

/// Destruct in place.
QTRUST_EXPORT void qmt_destruct(int type_id, void *data);

/// Copy value.
QTRUST_EXPORT int qmt_copy(int type_id, void *dst, const void *src);

/// Move value.
QTRUST_EXPORT int qmt_move(int type_id, void *dst, void *src);

/// Compare values.
QTRUST_EXPORT int qmt_equals(int type_id, const void *lhs, const void *rhs);

/// Type capability queries.
QTRUST_EXPORT int qmt_is_default_constructible(int type_id);
QTRUST_EXPORT int qmt_is_copy_constructible(int type_id);
QTRUST_EXPORT int qmt_is_move_constructible(int type_id);
QTRUST_EXPORT int qmt_is_destructible(int type_id);
QTRUST_EXPORT int qmt_is_equality_comparable(int type_id);

/// Utilities.
QTRUST_EXPORT int qmt_custom_type_count(void);
QTRUST_EXPORT int qmt_next_user_id(void);

#ifdef __cplusplus
} // extern "C"
#endif

QT_END_NAMESPACE

#endif // QMT_REGISTRY_H
