//! C ABI exports for QString.
//!
//! All functions use explicit C ABI with opaque handles.
//! Follows the same pattern as qbytearray_ffi.rs.

use std::os::raw::{c_char, c_int, c_void};

// Opaque handle for Rust-owned QString.
#[repr(transparent)]
#[derive(Clone, Copy)]
pub struct QStringHandle(pub *mut c_void);

impl QStringHandle {
    #[inline]
    pub const fn null() -> Self {
        QStringHandle(std::ptr::null_mut())
    }

    #[inline]
    pub fn is_null(&self) -> bool {
        self.0.is_null()
    }
}

// Creation functions

#[unsafe(no_mangle)]
pub extern "C" fn qstr_new() -> QStringHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        let s = crate::qstring::QString::null();
        QStringHandle(Box::into_raw(Box::new(s)) as *mut c_void)
    }))
    .unwrap_or_else(|_| QStringHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qstr_new_from_utf16(data: *const u16, len: c_int) -> QStringHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if data.is_null() || len < 0 {
            return QStringHandle::null();
        }
        let slice = unsafe { std::slice::from_raw_parts(data, len as usize) };
        let s = crate::qstring::QString::from_utf16(slice);
        QStringHandle(Box::into_raw(Box::new(s)) as *mut c_void)
    }))
    .unwrap_or_else(|_| QStringHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qstr_new_from_utf8(data: *const c_char) -> QStringHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if data.is_null() {
            return QStringHandle::null();
        }
        let cstr = unsafe { std::ffi::CStr::from_ptr(data) };
        let bytes = cstr.to_bytes();
        // decode UTF-8 to UTF-16
        let mut units: Vec<u16> = String::from_utf8_lossy(bytes).encode_utf16().collect();
        if units.is_empty() {
            // empty but non-null string
            let s = crate::qstring::QString::from_utf16(&[]);
            return QStringHandle(Box::into_raw(Box::new(s)) as *mut c_void);
        }
        let s = crate::qstring::QString::from_utf16(&units);
        QStringHandle(Box::into_raw(Box::new(s)) as *mut c_void)
    }))
    .unwrap_or_else(|_| QStringHandle::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qstr_clone(handle: QStringHandle) -> QStringHandle {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return QStringHandle::null();
        }
        let s_ptr = handle.0 as *const crate::qstring::QString;
        let cloned = unsafe { (*s_ptr).clone() };
        QStringHandle(Box::into_raw(Box::new(cloned)) as *mut c_void)
    }))
    .unwrap_or_else(|_| QStringHandle::null())
}

// Destroy a QString and free its memory.
#[unsafe(no_mangle)]
pub extern "C" fn qstr_destroy(handle: QStringHandle) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if !handle.is_null() {
            let _ = unsafe { Box::from_raw(handle.0 as *mut crate::qstring::QString) };
        }
    }))
    .ok();
}

// Size

#[unsafe(no_mangle)]
pub extern "C" fn qstr_size(handle: QStringHandle) -> usize {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 0;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).size() }
    }))
    .unwrap_or(0)
}

// Empty check

#[unsafe(no_mangle)]
pub extern "C" fn qstr_is_empty(handle: QStringHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 1;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        (unsafe { (*s_ptr).is_empty() } as c_int)
    }))
    .unwrap_or(1)
}

// Null check

#[unsafe(no_mangle)]
pub extern "C" fn qstr_is_null(handle: QStringHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 1;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        (unsafe { (*s_ptr).is_null() } as c_int)
    }))
    .unwrap_or(1)
}

// Const data

#[unsafe(no_mangle)]
pub extern "C" fn qstr_const_data(handle: QStringHandle) -> *const u16 {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            static EMPTY: u16 = 0;
            return &EMPTY as *const u16;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).const_data() }
    }))
    .unwrap_or_else(|_| {
        static EMPTY: u16 = 0;
        &EMPTY as *const u16
    })
}

// Data pointer

#[unsafe(no_mangle)]
pub extern "C" fn qstr_data(handle: QStringHandle) -> *mut u16 {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return std::ptr::null_mut();
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        let d = unsafe { (*s_ptr).data() };
        d as *mut u16
    }))
    .unwrap_or_else(|_| std::ptr::null_mut())
}

// Append

#[unsafe(no_mangle)]
pub extern "C" fn qstr_append(handle: QStringHandle, other: QStringHandle) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        if other.is_null() {
            return;
        }
        let h_ptr = handle.0 as *mut crate::qstring::QString;
        let o_ptr = other.0 as *const crate::qstring::QString;
        unsafe { (*h_ptr).append(&*o_ptr) }
    }))
    .ok();
}

// Clear

#[unsafe(no_mangle)]
pub extern "C" fn qstr_clear(handle: QStringHandle) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).clear() }
    }))
    .ok();
}

// Equality

#[unsafe(no_mangle)]
pub extern "C" fn qstr_equal(handle_a: QStringHandle, handle_b: QStringHandle) -> c_int {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle_a.is_null() && handle_b.is_null() {
            return 1;
        }
        if handle_a.is_null() || handle_b.is_null() {
            return 0;
        }

        let a = unsafe { &*(handle_a.0 as *const crate::qstring::QString) };
        let b = unsafe { &*(handle_b.0 as *const crate::qstring::QString) };

        if a.is_null() && b.is_null() {
            return 1;
        }
        if a.is_null() || b.is_null() {
            return 0;
        }

        (a.eq(b) as c_int)
    }))
    .unwrap_or(0)
}

// toUtf8

#[unsafe(no_mangle)]
pub extern "C" fn qstr_to_utf8(handle: QStringHandle) -> *mut c_void {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return std::ptr::null_mut();
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        let ba = unsafe { (*s_ptr).to_utf8() };
        Box::into_raw(Box::new(ba)) as *mut c_void
    }))
    .unwrap_or_else(|_| std::ptr::null_mut())
}

// UTF-16 data

#[unsafe(no_mangle)]
pub extern "C" fn qstr_utf16_data(handle: QStringHandle) -> *const u16 {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return std::ptr::null();
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).utf16_data() }
    }))
    .unwrap_or(std::ptr::null())
}

// UTF-16 size

#[unsafe(no_mangle)]
pub extern "C" fn qstr_utf16_size(handle: QStringHandle) -> usize {
    qstr_size(handle)
}

// Empty check

#[unsafe(no_mangle)]
pub extern "C" fn qstr_utf16_is_empty(handle: QStringHandle) -> c_int {
    qstr_is_empty(handle)
}

// Null check

#[unsafe(no_mangle)]
pub extern "C" fn qstr_utf16_is_null(handle: QStringHandle) -> c_int {
    qstr_is_null(handle)
}

// Capacity

#[unsafe(no_mangle)]
pub extern "C" fn qstr_capacity(handle: QStringHandle) -> usize {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 0;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).capacity() }
    }))
    .unwrap_or(0)
}

// Reserve

#[unsafe(no_mangle)]
pub extern "C" fn qstr_reserve(handle: QStringHandle, new_capacity: usize) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() || new_capacity == 0 {
            return;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).reserve(new_capacity) }
    }))
    .ok();
}

// Resize

#[unsafe(no_mangle)]
pub extern "C" fn qstr_resize(handle: QStringHandle, new_size: usize) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).resize(new_size) }
    }))
    .ok();
}

// Resize with char

#[unsafe(no_mangle)]
pub extern "C" fn qstr_resize_with_char(handle: QStringHandle, new_size: usize, fill_char: u16) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).resize_with_char(new_size, fill_char) }
    }))
    .ok();
}

// Resize for overwrite

#[unsafe(no_mangle)]
pub extern "C" fn qstr_resize_for_overwrite(handle: QStringHandle, new_size: usize) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).resize_for_overwrite(new_size) }
    }))
    .ok();
}

// Insert char

#[unsafe(no_mangle)]
pub extern "C" fn qstr_insert_char(handle: QStringHandle, pos: usize, ch: u16) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).insert_char(pos, ch) }
    }))
    .ok();
}

// Remove range

#[unsafe(no_mangle)]
pub extern "C" fn qstr_remove_range(handle: QStringHandle, start: usize, len: usize) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).remove_range(start, len) }
    }))
    .ok();
}

// Append UTF-16

#[unsafe(no_mangle)]
pub extern "C" fn qstr_append_utf16(handle: QStringHandle, code_units: *const u16, len: usize) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        if code_units.is_null() {
            return;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        let slice = unsafe { std::slice::from_raw_parts(code_units, len) };
        unsafe { (*s_ptr).append_utf16(slice) }
    }))
    .ok();
}

// Prepend char

#[unsafe(no_mangle)]
pub extern "C" fn qstr_prepend_char(handle: QStringHandle, ch: u16) {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return;
        }
        let s_ptr = handle.0 as *mut crate::qstring::QString;
        unsafe { (*s_ptr).prepend_char(ch) }
    }))
    .ok();
}

// Debug

#[unsafe(no_mangle)]
pub extern "C" fn qstr_debug(handle: QStringHandle) -> *const c_char {
    std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| -> *const c_char {
        if handle.is_null() {
            return b"null\0".as_ptr() as *const c_char;
        }
        let _s_ptr = handle.0 as *mut crate::qstring::QString;
        // Minimal stub: returning owned debug strings over FFI would require ownership contract.
        b"\0".as_ptr() as *const c_char
    }))
    .unwrap_or_else(|_| b"\0".as_ptr() as *const c_char)
}
