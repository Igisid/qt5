// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QMT_REGISTRY_H
#define QMT_REGISTRY_H

#include <QtCore/QMetaType/qmt_type_ops.h>
#include <cstddef>

QT_BEGIN_NAMESPACE

#ifdef __cplusplus
extern "C" {
#endif

/// Initialize the global type registry.
void qmt_init_registry(void);

/// Opaque descriptor handle.
struct QmtDescriptor;

/// Get type descriptor by ID.
const struct QmtDescriptor *qmt_descriptor(int type_id);

/// Get type name string by ID.
const char *qmt_type_name(int type_id);

/// Get type size.
size_t qmt_size_of(int type_id);

/// Get type alignment.
size_t qmt_align_of(int type_id);

/// Get type flags.
uint qmt_type_flags(int type_id);

/// Check if registered.
int qmt_is_registered(int type_id);

/// Find type by name.
int qmt_from_name(const char *name);

/// Register custom type.
int qmt_register_type(const char *name, const struct QmtTypeOperations *operations);

/// Unregister type.
int qmt_unregister_type(int type_id);

/// Get operations handle.
const void *qmt_get_type_operations(int type_id);

/// Create a value.
void *qmt_create(int type_id, const void *copy);

/// Destroy a value.
void qmt_destroy(int type_id, void *data);

/// Construct in pre-allocated storage.
void *qmt_construct(void *where, int type_id, const void *copy);

/// Destruct in place.
void qmt_destruct(int type_id, void *data);

/// Copy value.
int qmt_copy(int type_id, void *dst, const void *src);

/// Move value.
int qmt_move(int type_id, void *dst, void *src);

/// Compare values.
int qmt_equals(int type_id, const void *lhs, const void *rhs);

/// Type capability queries.
int qmt_is_default_constructible(int type_id);
int qmt_is_copy_constructible(int type_id);
int qmt_is_move_constructible(int type_id);
int qmt_is_destructible(int type_id);
int qmt_is_equality_comparable(int type_id);

/// Utilities.
int qmt_custom_type_count(void);

#ifdef __cplusplus
} // extern "C"
#endif

QT_END_NAMESPACE

#endif // QMT_REGISTRY_H
