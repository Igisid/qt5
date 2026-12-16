//! C ABI exports for QVariant.
//!
//! All entry points are panic-safe: a Rust panic is caught at the FFI
//! boundary and converted into a safe fallback value (null handle / zero /
//! false). Opaque handles own a boxed [`QVariant`] and must be released with
//! `qvar_destroy`.

use std::ffi::c_char;
use std::os::raw::{c_int, c_void};
use std::panic::catch_unwind;

use crate::qmetatype_ffi::qmt_type_name;
use crate::qvariant::QVariant;

/// Opaque handle for a Rust-owned QVariant.
#[repr(transparent)]
#[derive(Clone, Copy)]
pub struct QVariantHandle(pub *mut c_void);

impl QVariantHandle {
    #[inline]
    pub const fn null() -> Self {
        QVariantHandle(std::ptr::null_mut())
    }

    #[inline]
    pub fn is_null(&self) -> bool {
        self.0.is_null()
    }
}

fn box_variant(v: QVariant) -> QVariantHandle {
    QVariantHandle(Box::into_raw(Box::new(v)) as *mut c_void)
}

/// Create an invalid (null) QVariant.
///
/// # Safety
/// The returned handle must be destroyed with `qvar_destroy`.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_new() -> QVariantHandle {
    catch_unwind(std::panic::AssertUnwindSafe(|| box_variant(QVariant::new())))
        .unwrap_or_else(|_| QVariantHandle::null())
}

/// Create a QVariant of `type_id`, copying `*copy` if non-null or
/// default-constructing when `copy` is null.
///
/// # Safety
/// - If `copy` is non-null it must point to a live value of `type_id`.
/// - The returned handle must be destroyed with `qvar_destroy`.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_from_type(type_id: c_int, copy: *const c_void) -> QVariantHandle {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        let copy_opt = if copy.is_null() { None } else { Some(copy) };
        let v = unsafe { QVariant::from_meta_type(type_id, copy_opt) };
        box_variant(v)
    }))
    .unwrap_or_else(|_| QVariantHandle::null())
}

/// Create a QVariant by move-constructing from `*src`, leaving `src` in a
/// moved-from state that the caller remains responsible for destroying.
///
/// # Safety
/// - `src` must point to a live value of `type_id`.
/// - The returned handle must be destroyed with `qvar_destroy`.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_from_type_move(type_id: c_int, src: *mut c_void) -> QVariantHandle {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        let v = unsafe { QVariant::from_meta_type_move(type_id, src) };
        box_variant(v)
    }))
    .unwrap_or_else(|_| QVariantHandle::null())
}

/// Deep-copy a QVariant. Returns a null handle only for a null input handle
/// or if allocation fails.
///
/// # Safety
/// - `handle` must be a valid QVariantHandle returned by this crate, or null.
/// - The returned handle must be destroyed with `qvar_destroy`.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_clone(handle: QVariantHandle) -> QVariantHandle {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return QVariantHandle::null();
        }
        let v = unsafe { &*(handle.0 as *const QVariant) };
        box_variant(v.clone_variant())
    }))
    .unwrap_or_else(|_| QVariantHandle::null())
}

/// Destroy a QVariant and release its storage.
///
/// # Safety
/// - `handle` must be a valid QVariantHandle returned by this crate, or null.
/// - Must not be used again after this call.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_destroy(handle: QVariantHandle) {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if !handle.is_null() {
            let _ = unsafe { Box::from_raw(handle.0 as *mut QVariant) };
        }
    }))
    .ok();
}

/// Reset a QVariant to the invalid/null state and release any contained value.
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate, or null.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_clear(handle: QVariantHandle) {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if !handle.is_null() {
            let v = unsafe { &mut *(handle.0 as *mut QVariant) };
            v.clear();
        }
    }))
    .ok();
}

/// Type ID stored in the variant, or 0 for invalid/null handle.
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate, or null.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_type_id(handle: QVariantHandle) -> c_int {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 0;
        }
        let v = unsafe { &*(handle.0 as *const QVariant) };
        v.type_id() as c_int
    }))
    .unwrap_or(0)
}

/// Type name pointer (owned by the Rust registry cache) or null for invalid.
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate, or null.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_type_name(handle: QVariantHandle) -> *const c_char {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return std::ptr::null();
        }
        let v = unsafe { &*(handle.0 as *const QVariant) };
        qmt_type_name(v.type_id())
    }))
    .unwrap_or_else(|_| std::ptr::null())
}

/// Whether the variant holds a valid registered type.
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate, or null.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_is_valid(handle: QVariantHandle) -> c_int {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 0;
        }
        let v = unsafe { &*(handle.0 as *const QVariant) };
        v.is_valid() as c_int
    }))
    .unwrap_or(0)
}

/// Whether the variant is invalid, typed-null, or holds a null pointer.
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate, or null.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_is_null(handle: QVariantHandle) -> c_int {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 1;
        }
        let v = unsafe { &*(handle.0 as *const QVariant) };
        v.is_null() as c_int
    }))
    .unwrap_or(1)
}

/// Whether the variant is detached from any other variant (always true here).
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate, or null.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_is_detached(handle: QVariantHandle) -> c_int {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 0;
        }
        let v = unsafe { &*(handle.0 as *const QVariant) };
        v.is_detached() as c_int
    }))
    .unwrap_or(0)
}

/// No-op detach (all copies are already deeply owned).
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate, or null.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_detach(handle: QVariantHandle) {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if !handle.is_null() {
            let v = unsafe { &mut *(handle.0 as *mut QVariant) };
            v.detach();
        }
    }))
    .ok();
}

/// Pointer to the contained value (never null for a live handle; points at
/// internal scratch storage for invalid variants).
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_const_data(handle: QVariantHandle) -> *const c_void {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return std::ptr::null();
        }
        let v = unsafe { &*(handle.0 as *const QVariant) };
        v.const_data()
    }))
    .unwrap_or_else(|_| std::ptr::null())
}

/// Mutable pointer to the contained value. Clears the null flag.
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_data(handle: QVariantHandle) -> *mut c_void {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return std::ptr::null_mut();
        }
        let v = unsafe { &mut *(handle.0 as *mut QVariant) };
        v.data_mut()
    }))
    .unwrap_or_else(|_| std::ptr::null_mut())
}

/// Compare two variants using Qt equality semantics (same-type via
/// QMetaType operations, cross-type numeric promotion). Returns 1/0, or -1
/// for null handles or unsupported comparison.
///
/// # Safety
/// `lhs` and `rhs` must be valid QVariantHandles returned by this crate.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_equals(lhs: QVariantHandle, rhs: QVariantHandle) -> c_int {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if lhs.is_null() || rhs.is_null() {
            return -1;
        }
        let a = unsafe { &*(lhs.0 as *const QVariant) };
        let b = unsafe { &*(rhs.0 as *const QVariant) };
        a.equals(b) as c_int
    }))
    .unwrap_or(-1)
}

/// Whether the variant can be converted to `target_type_id`.
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate, or null.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_can_convert(handle: QVariantHandle, target_type_id: c_int) -> c_int {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 0;
        }
        let v = unsafe { &*(handle.0 as *const QVariant) };
        v.can_convert(target_type_id) as c_int
    }))
    .unwrap_or(0)
}

/// Attempt to convert the variant to `target_type_id`. Returns 1 on success.
///
/// # Safety
/// `handle` must be a valid QVariantHandle returned by this crate, or null.
#[unsafe(no_mangle)]
pub extern "C" fn qvar_convert(handle: QVariantHandle, target_type_id: c_int) -> c_int {
    catch_unwind(std::panic::AssertUnwindSafe(|| {
        if handle.is_null() {
            return 0;
        }
        let v = unsafe { &mut *(handle.0 as *mut QVariant) };
        v.convert(target_type_id) as c_int
    }))
    .unwrap_or(0)
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::qmetatype::type_ids;

    #[test]
    fn test_null_handle_is_safe() {
        let null = QVariantHandle::null();
        assert_eq!(qvar_type_id(null), 0);
        assert_eq!(qvar_type_name(null), std::ptr::null());
        assert_eq!(qvar_is_valid(null), 0);
        assert_eq!(qvar_is_null(null), 1);
        assert_eq!(qvar_is_detached(null), 0);
        assert_eq!(qvar_const_data(null), std::ptr::null());
        assert_eq!(qvar_data(null), std::ptr::null_mut());
        assert_eq!(qvar_equals(null, null), -1);
        assert_eq!(qvar_can_convert(null, type_ids::INT), 0);
        assert_eq!(qvar_convert(null, type_ids::INT), 0);
        assert!(qvar_clone(null).is_null());
        qvar_destroy(null);
        qvar_clear(null);
        qvar_detach(null);
    }

    #[test]
    fn test_handle_lifecycle_clone_and_convert() {
        let value: std::ffi::c_int = 42;
        let handle = qvar_from_type(
            type_ids::INT,
            &value as *const std::ffi::c_int as *const std::os::raw::c_void,
        );
        assert!(!handle.is_null());
        assert_eq!(qvar_type_id(handle), type_ids::INT);
        assert_eq!(qvar_is_valid(handle), 1);
        assert_eq!(qvar_is_null(handle), 0);
        assert_eq!(qvar_can_convert(handle, type_ids::INT), 1);
        assert_eq!(qvar_can_convert(handle, type_ids::DOUBLE), 0);
        let name = qvar_type_name(handle);
        assert!(!name.is_null());

        let stored = unsafe {
            *(qvar_const_data(handle) as *const std::ffi::c_int)
        };
        assert_eq!(stored, 42);

        let clone = qvar_clone(handle);
        assert!(!clone.is_null());
        assert_ne!(qvar_const_data(handle), qvar_const_data(clone));
        assert_eq!(qvar_equals(handle, clone), 1);
        unsafe {
            *(qvar_data(clone) as *mut std::ffi::c_int) = 7;
        }
        assert_eq!(qvar_equals(handle, clone), 0);
        assert_eq!(
            unsafe { *(qvar_const_data(handle) as *const std::ffi::c_int) },
            42
        );
        assert_eq!(
            unsafe { *(qvar_const_data(clone) as *const std::ffi::c_int) },
            7
        );

        assert_eq!(qvar_convert(handle, type_ids::INT), 1);
        assert_eq!(qvar_type_id(handle), type_ids::INT);
        assert_eq!(qvar_convert(handle, type_ids::DOUBLE), 0);
        assert_eq!(qvar_type_id(handle), type_ids::DOUBLE);
        assert_eq!(qvar_is_valid(handle), 1);
        assert_eq!(qvar_is_null(handle), 1);
        assert_eq!(qvar_equals(handle, clone), 0);

        qvar_clear(clone);
        assert_eq!(qvar_is_valid(clone), 0);
        assert_eq!(qvar_is_null(clone), 1);
        assert_eq!(qvar_type_id(clone), 0);

        qvar_destroy(handle);
        qvar_destroy(clone);
    }

    #[test]
    fn test_typed_null_and_move_construction() {
        let typed_null = qvar_from_type(type_ids::INT, std::ptr::null());
        assert!(!typed_null.is_null());
        assert_eq!(qvar_type_id(typed_null), type_ids::INT);
        assert_eq!(qvar_is_valid(typed_null), 1);
        assert_eq!(qvar_is_null(typed_null), 1);
        let ptr = qvar_data(typed_null);
        assert!(!ptr.is_null());
        assert_eq!(qvar_is_null(typed_null), 0);

        let value: std::ffi::c_int = 99;
        let mut source = value;
        let moved = qvar_from_type_move(
            type_ids::INT,
            &mut source as *mut std::ffi::c_int as *mut std::os::raw::c_void,
        );
        assert_eq!(
            unsafe { *(qvar_const_data(moved) as *const std::ffi::c_int) },
            99
        );

        let null_ptr: *mut std::os::raw::c_void = std::ptr::null_mut();
        let null_variant = qvar_from_type(
            type_ids::VOID_STAR,
            &null_ptr as *const *mut std::os::raw::c_void as *const std::os::raw::c_void,
        );
        assert_eq!(qvar_is_valid(null_variant), 1);
        assert_eq!(qvar_is_null(null_variant), 1);

        let null_typed = qvar_from_type(type_ids::NULLPTR, std::ptr::null());
        assert_eq!(qvar_is_valid(null_typed), 1);
        assert_eq!(qvar_is_null(null_typed), 1);
        assert_eq!(qvar_equals(null_typed, null_typed), 1);

        qvar_destroy(typed_null);
        qvar_destroy(moved);
        qvar_destroy(null_variant);
        qvar_destroy(null_typed);
    }
}
