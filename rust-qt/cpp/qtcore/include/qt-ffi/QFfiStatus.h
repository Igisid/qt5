#ifndef QTRUST_QT_ffi_QFFISTATUS_H
#define QTRUST_QT_ffi_QFFISTATUS_H

// ---------------------------------------------------------------------------
// FFI status codes — mirrors qt_ffi::QFfiStatus from Rust
// ---------------------------------------------------------------------------

/**
 * FFI status codes used by QObject FFI functions.
 *
 * These values correspond exactly to qt_ffi::QFfiStatus in Rust.
 */
enum class QFfiStatus : int {
    QObjectOk = 0,
    QObjectInvalidHandle = 1,
    QObjectInvalidParent = 2,
    QObjectCycleDetected = 3,
    QObjectThreadViolation = 4,
    QObjectAlreadyDestroyed = 5,
    QObjectNullOutputPointer = 6,
};

#endif // QTRUST_QT_ffi_QFFISTATUS_H
