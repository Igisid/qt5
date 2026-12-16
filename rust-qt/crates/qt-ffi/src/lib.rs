use std::os::raw::{c_char, c_void};

/// Opaque handle for Rust-owned QByteArray.
///
/// The C++ layer receives this as `void*` through the FFI.
/// Lifetime is managed through explicit create/destroy pairs.
#[repr(transparent)]
#[derive(Clone, Copy)]
pub struct QByteArrayHandle(pub *mut c_void);

impl QByteArrayHandle {
    /// Create an invalid/null handle.
    #[inline]
    pub const fn null() -> Self {
        QByteArrayHandle(std::ptr::null_mut())
    }

    /// Check if handle is null/invalid.
    #[inline]
    pub fn is_null(&self) -> bool {
        self.0.is_null()
    }
}

impl PartialEq for QByteArrayHandle {
    fn eq(&self, other: &Self) -> bool {
        self.0 == other.0
    }
}

/// Status codes for FFI operations that can fail.
#[repr(C)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum FfiStatus {
    Ok = 0,
    ErrorNullPointer = 1,
    ErrorInvalidHandle = 2,
    ErrorAllocationFailed = 3,
}

impl From<bool> for FfiStatus {
    fn from(success: bool) -> Self {
        if success {
            FfiStatus::Ok
        } else {
            FfiStatus::ErrorNullPointer
        }
    }
}

/// Error message buffer returned by FFI functions.
#[repr(C)]
pub struct FfiError {
    pub status: FfiStatus,
    pub message: [c_char; 255],
}

impl FfiError {
    pub const fn ok() -> Self {
        FfiError {
            status: FfiStatus::Ok,
            message: [0; 255],
        }
    }
}

// ---------------------------------------------------------------------------
// QObject FFI types
// ---------------------------------------------------------------------------

/// Opaque handle for a C++ QObject pointer.
///
/// The handle is an opaque `void*` that represents a pointer to a
/// C++ `QObject` instance.  Rust uses the pointed-to address as an
/// identity value but must never dereference it.
#[repr(transparent)]
#[derive(Clone, Copy, PartialEq, Eq, Hash)]
pub struct QObjectHandle(pub *mut c_void);

impl QObjectHandle {
    /// Create an invalid/null handle.
    #[inline]
    pub const fn null() -> Self {
        QObjectHandle(std::ptr::null_mut())
    }

    /// Check if handle is null/invalid.
    #[inline]
    pub fn is_null(&self) -> bool {
        self.0.is_null()
    }
}

/// Additional FfiStatus codes used by QObject FFI.
#[repr(C)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum QFfiStatus {
    /// Operation succeeded.
    QObjectOk = 0,
    /// A null/invalid QObject handle was provided.
    QObjectInvalidHandle = 1,
    /// The specified parent pointer is invalid.
    QObjectInvalidParent = 2,
    /// Setting the parent would create a cycle in the object graph.
    QObjectCycleDetected = 3,
    /// Thread-affinity rule was violated.
    QObjectThreadViolation = 4,
    /// The object has already been destroyed / unregistered.
    QObjectAlreadyDestroyed = 5,
    /// Null pointer was provided for an out-parameter.
    QObjectNullOutputPointer = 6,
}
