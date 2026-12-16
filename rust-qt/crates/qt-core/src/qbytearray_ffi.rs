//! C ABI exports for QByteArray.
//!
//! All functions use explicit C ABI with opaque handles.

use std::os::raw::{c_char, c_void};

use crate::qbytearray::QByteArray;

/// Opaque handle for Rust-owned QByteArray.
#[repr(transparent)]
#[derive(Clone, Copy)]
pub struct QByteArrayHandle(pub *mut c_void);

impl QByteArrayHandle {
    #[inline]
    pub const fn null() -> Self {
        QByteArrayHandle(std::ptr::null_mut())
    }

    #[inline]
    pub fn is_null(&self) -> bool {
        self.0.is_null()
    }
}

/// Create a null QByteArray.
///
/// # Safety
/// The returned handle must be destroyed with `qba_destroy` when no longer needed.
#[unsafe(no_mangle)]
pub extern "C" fn qba_new() -> QByteArrayHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        let ba = crate::QByteArray::null();
        QByteArrayHandle(Box::into_raw(Box::new(ba)) as *mut c_void)
    }))
    .unwrap_or_else(|_| QByteArrayHandle::null())
}

/// Create a QByteArray from a C string (null-terminated).
/// Copies the data.
///
/// # Safety
/// - `data` must point to a null-terminated string, or be null.
/// - The returned handle must be destroyed with `qba_destroy`.
#[unsafe(no_mangle)]
pub extern "C" fn qba_new_from_cstr(data: *const c_char) -> QByteArrayHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        let ba = crate::qbytearray::QByteArray::from_cstr(data)
            .unwrap_or_else(crate::qbytearray::QByteArray::null);
        QByteArrayHandle(Box::into_raw(Box::new(ba)) as *mut c_void)
    }))
    .unwrap_or_else(|_| QByteArrayHandle::null())
}

/// Create a QByteArray from a byte buffer (with explicit length).
/// Copies the data.
///
/// # Safety
/// - `data` must point to a valid buffer of at least `len` bytes.
/// - The returned handle must be destroyed with `qba_destroy`.
#[unsafe(no_mangle)]
pub extern "C" fn qba_new_from_ptr(data: *const u8, len: usize) -> QByteArrayHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        let ba = crate::qbytearray::QByteArray::from_ptr(data, len)
            .unwrap_or_else(crate::qbytearray::QByteArray::null);
        QByteArrayHandle(Box::into_raw(Box::new(ba)) as *mut c_void)
    }))
    .unwrap_or_else(|_| QByteArrayHandle::null())
}

/// Clone a QByteArray.
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle returned by this crate.
/// - The returned handle must be destroyed with `qba_destroy`.
#[unsafe(no_mangle)]
pub extern "C" fn qba_clone(handle: QByteArrayHandle) -> QByteArrayHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return QByteArrayHandle::null();
        }
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        let cloned = unsafe { (*ba_ptr).clone_inner() };
        QByteArrayHandle(Box::into_raw(Box::new(cloned)) as *mut c_void)
    }))
    .unwrap_or_else(|_| QByteArrayHandle::null())
}

/// Destroy a QByteArray and free its memory.
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle returned by this crate.
#[unsafe(no_mangle)]
pub extern "C" fn qba_destroy(handle: QByteArrayHandle) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if !handle.is_null() {
            let _ = unsafe { Box::from_raw(handle.0 as *mut crate::qbytearray::QByteArray) };
        }
    }))
    .ok();
}

/// Get the size of a QByteArray in bytes.
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
#[unsafe(no_mangle)]
pub extern "C" fn qba_size(handle: QByteArrayHandle) -> std::os::raw::c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 0;
        }
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        unsafe { (*ba_ptr).size() as std::os::raw::c_int }
    }))
    .unwrap_or(0)
}

/// Check if a QByteArray is empty (size == 0).
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
#[unsafe(no_mangle)]
pub extern "C" fn qba_is_empty(handle: QByteArrayHandle) -> std::os::raw::c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 1;
        }
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        (unsafe { (*ba_ptr).is_empty() } as std::os::raw::c_int)
    }))
    .unwrap_or(1)
}

/// Check if a QByteArray is null (default-constructed).
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
#[unsafe(no_mangle)]
pub extern "C" fn qba_is_null(handle: QByteArrayHandle) -> std::os::raw::c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 1;
        }
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        (unsafe { (*ba_ptr).is_null() } as std::os::raw::c_int)
    }))
    .unwrap_or(1)
}

/// Get a pointer to the constant data.
///
/// Returns a null pointer if the QByteArray is null.
/// Otherwise returns a pointer to the internal data (null-terminated by Qt convention).
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
/// - The returned pointer is valid only as long as the QByteArray exists and is not mutated.
#[unsafe(no_mangle)]
pub extern "C" fn qba_const_data(handle: QByteArrayHandle) -> *const c_char {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            // Return pointer to static empty string
            static EMPTY: u8 = 0;
            return &EMPTY as *const u8 as *const c_char;
        }
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        unsafe { (*ba_ptr).const_data() }
    }))
    .unwrap_or_else(|_| {
        static EMPTY: u8 = 0;
        &EMPTY as *const u8 as *const c_char
    })
}

/// Get a mutable pointer to the data.
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
/// - The pointer must not be used after the QByteArray is dropped.
#[unsafe(no_mangle)]
pub extern "C" fn qba_data(handle: QByteArrayHandle) -> *mut u8 {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return std::ptr::null_mut();
        }
        let ba_ptr = handle.0 as *mut QByteArray;
        let d = unsafe { (*ba_ptr).data() };
        d as *mut u8
    }))
    .unwrap_or_else(|_| std::ptr::null_mut())
}

/// Append a byte to the QByteArray.
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
#[unsafe(no_mangle)]
pub extern "C" fn qba_append_byte(handle: QByteArrayHandle, byte: u8) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        unsafe { (*ba_ptr).append_byte(byte) }
    }))
    .ok();
}

/// Append bytes from a buffer.
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
/// - `data` must point to at least `len` bytes.
#[unsafe(no_mangle)]
pub extern "C" fn qba_append(handle: QByteArrayHandle, data: *const u8, len: usize) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() || data.is_null() {
            return;
        }
        let slice = unsafe { std::slice::from_raw_parts(data, len) };
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        unsafe { (*ba_ptr).append_slice(slice) }
    }))
    .ok();
}

/// Clear the QByteArray (set size to 0).
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
#[unsafe(no_mangle)]
pub extern "C" fn qba_clear(handle: QByteArrayHandle) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        unsafe { (*ba_ptr).clear() }
    }))
    .ok();
}

/// Resize the QByteArray.
///
/// If growing, fills new bytes with `fill_byte`.
/// If shrinking, truncates.
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
#[unsafe(no_mangle)]
pub extern "C" fn qba_resize(handle: QByteArrayHandle, new_size: i32, fill_byte: u8) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        unsafe { (*ba_ptr).resize(new_size as i64, fill_byte) }
    }))
    .ok();
}

/// Compare two QByteArrays for equality.
///
/// # Safety
/// - Both handles must be valid QByteArrayHandles.
#[unsafe(no_mangle)]
pub extern "C" fn qba_equal(
    handle_a: QByteArrayHandle,
    handle_b: QByteArrayHandle,
) -> std::os::raw::c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle_a.is_null() && handle_b.is_null() {
            return 1;
        }
        if handle_a.is_null() || handle_b.is_null() {
            return 0;
        }

        let a = unsafe { &*(handle_a.0 as *const crate::qbytearray::QByteArray) };
        let b = unsafe { &*(handle_b.0 as *const crate::qbytearray::QByteArray) };

        if a.is_null() && b.is_null() {
            return 1;
        }
        if a.is_null() || b.is_null() {
            return 0;
        }

        let size_a = a.size();
        let size_b = b.size();
        if size_a != size_b {
            return 0;
        }
        if size_a == 0 {
            return 1;
        }

        let a_bytes = unsafe { std::slice::from_raw_parts(a.data(), size_a as usize) };
        let b_bytes = unsafe { std::slice::from_raw_parts(b.data(), size_b as usize) };

        (a_bytes == b_bytes) as std::os::raw::c_int
    }))
    .unwrap_or(0)
}

/// Get the capacity (allocated space) of a QByteArray.
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
#[unsafe(no_mangle)]
pub extern "C" fn qba_capacity(handle: QByteArrayHandle) -> usize {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 0;
        }
        let ba_ptr = handle.0 as *const crate::qbytearray::QByteArray;
        unsafe { (*ba_ptr).capacity() }
    }))
    .unwrap_or(0)
}

/// Reserve capacity. Does not change size.
///
/// # Safety
/// - `handle` must be a valid QByteArrayHandle.
#[unsafe(no_mangle)]
pub extern "C" fn qba_reserve(handle: QByteArrayHandle, new_capacity: usize) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() || new_capacity == 0 {
            return;
        }
        let ba_ptr = handle.0 as *mut crate::qbytearray::QByteArray;
        unsafe { (*ba_ptr).reserve(new_capacity) }
    }))
    .ok();
}
