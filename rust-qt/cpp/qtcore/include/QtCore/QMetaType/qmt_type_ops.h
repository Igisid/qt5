// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#ifndef QMT_TYPE_OPS_H
#define QMT_TYPE_OPS_H

#include <cstdint>
#include <cstddef>

// Qt type aliases for compatibility
#ifndef QT_BEGIN_NAMESPACE
#define QT_BEGIN_NAMESPACE
#define QT_END_NAMESPACE
#endif
using uint = uint32_t;
using ushort = uint16_t;
using qsizetype = std::ptrdiff_t;

#ifndef QMTI_MUTABLE
#define QMTI_MUTABLE
#endif

QT_BEGIN_NAMESPACE

// ============================================================================
// C-compatible type flags
// ============================================================================

enum class QmtTypeFlag : uint16_t {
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

// ============================================================================
// C-compatible type operations descriptor
// ============================================================================

struct QmtTypeOperations {
    // Type information
    uint size;
    ushort alignment;
    uint flags;

    // Operation function pointers
    void (*default_constructor)(const struct QmtTypeOperations *, void *);
    void (*copy_constructor)(const struct QmtTypeOperations *, void *, const void *);
    void (*move_constructor)(const struct QmtTypeOperations *, void *, void *);
    void (*destructor)(const struct QmtTypeOperations *, void *);
    void (*compare_equality)(const struct QmtTypeOperations *, const void *, const void *, int *);
};

// ============================================================================
// Built-in type IDs
// ============================================================================

enum QmtBuiltInTypeId : int {
    QmtUnknownType = 0,
    QmtBool = 1,
    QmtInt = 2,
    QmtUInt = 3,
    QmtLongLong = 4,
    QmtULongLong = 5,
    QmtDouble = 6,
    QmtQChar = 7,
    QmtQVariantMap = 8,
    QmtQVariantList = 9,
    QmtQString = 10,
    QmtQStringList = 11,
    QmtQByteArray = 12,
    QmtQBitArray = 13,
    QmtQDate = 14,
    QmtQTime = 15,
    QmtQDateTime = 16,
    QmtQUrl = 17,
    QmtQLocale = 18,
    QmtQRect = 19,
    QmtQRectF = 20,
    QmtQSize = 21,
    QmtQSizeF = 22,
    QmtQLine = 23,
    QmtQLineF = 24,
    QmtQPoint = 25,
    QmtQPointF = 26,
    QmtQVariantHash = 28,
    QmtQUuid = 30,
    QmtVoidStar = 31,
    QmtLong = 32,
    QmtShort = 33,
    QmtChar = 34,
    QmtULong = 35,
    QmtUShort = 36,
    QmtUChar = 37,
    QmtFloat = 38,
    QmtQObjectStar = 39,
    QmtSChar = 40,
    QmtQVariant = 41,
    QmtQModelIndex = 42,
    QmtVoid = 43,
    QmtQRegularExpression = 44,
    QmtQJsonValue = 45,
    QmtQJsonObject = 46,
    QmtQJsonArray = 47,
    QmtQJsonDocument = 48,
    QmtQByteArrayList = 49,
    QmtQPersistentModelIndex = 50,
    QmtNullptr = 51,
    QmtQCborSimpleType = 52,
    QmtQCborValue = 53,
    QmtQCborArray = 54,
    QmtQCborMap = 55,
    QmtChar16 = 56,
    QmtChar32 = 57,
    QmtQVariantPair = 58,
    QmtFloat16 = 63,
    QmtFirstCoreType = QmtBool,
    QmtLastCoreType = QmtFloat16,
    QmtFirstGuiType = 0x1000,
    QmtLastGuiType = 0x1017,
    QmtFirstWidgetsType = 0x2000,
    QmtLastWidgetsType = 0x2000,
    QmtHighestInternalId = QmtLastWidgetsType,
    QmtUser = 65536,
};

QT_END_NAMESPACE

#endif // QMT_TYPE_OPS_H
