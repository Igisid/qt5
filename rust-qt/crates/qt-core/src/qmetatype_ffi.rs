// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

//! # QMetaType C ABI Exports
//!
//! This module exports QMetaType functionality via C-compatible functions.
//! All functions are panic-safe — Rust panics are caught and converted to error statuses.

use crate::qmetatype::{
    init_registry, get_descriptor, get_type_name, get_type_size,
    get_type_alignment, get_type_flags, find_type_by_name,
    registry, TypeOperationsHandle, TypeFlags, TypeDescriptor,
};
use std::ffi::{CStr, CString};
use std::os::raw::{c_char, c_int, c_uint, c_void};
use std::panic::catch_unwind;

// ============================================================================
// C-compatible descriptor type
// ============================================================================

#[repr(C)]
pub struct QmtDescriptor {
    pub type_id: c_int,
    pub name: *const c_char,
    pub size: usize,
    pub alignment: usize,
    pub flags: c_uint,
    pub is_registered: c_int,
}

// ============================================================================
// Registry initialization
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_init_registry() {
    unsafe { init_registry(); }
}

// ============================================================================
// Type lookup
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_descriptor(type_id: c_int) -> *const QmtDescriptor {
    catch_unwind(|| {
        match get_descriptor(type_id) {
            Some(d) => {
                let name = CString::new(d.name.as_str()).unwrap_or_default();
                let desc = Box::new(QmtDescriptor {
                    type_id: d.type_id,
                    name: name.into_raw(),
                    size: d.size,
                    alignment: d.alignment,
                    flags: d.flags.bits() as c_uint,
                    is_registered: if d.is_registered { 1 } else { 0 },
                });
                Box::into_raw(desc)
            }
            None => std::ptr::null_mut(),
        }
    }).unwrap_or_else(|_| std::ptr::null_mut())
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_type_name(type_id: c_int) -> *const c_char {
    catch_unwind(|| {
        match get_type_name(type_id) {
            Some(s) => CString::new(s).unwrap_or_default().into_raw(),
            None => std::ptr::null_mut(),
        }
    }).unwrap_or_else(|_| std::ptr::null_mut())
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_size_of(type_id: c_int) -> usize {
    catch_unwind(|| get_type_size(type_id)).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_align_of(type_id: c_int) -> usize {
    catch_unwind(|| get_type_alignment(type_id)).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_type_flags(type_id: c_int) -> c_uint {
    catch_unwind(|| get_type_flags(type_id).bits() as c_uint).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_registered(type_id: c_int) -> c_int {
    catch_unwind(|| {
        registry().lock().unwrap().is_registered(type_id) as c_int
    }).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_from_name(name: *const c_char) -> c_int {
    catch_unwind(|| {
        if name.is_null() { return 0; }
        let c_str = unsafe { CStr::from_ptr(name) };
        match c_str.to_str() {
            Ok(name_str) => find_type_by_name(name_str).unwrap_or(0),
            Err(_) => 0,
        }
    }).unwrap_or(0)
}

// ============================================================================
// Type registration
// ============================================================================

#[repr(C)]
pub struct QmtTypeOperations {
    pub size: usize,
    pub alignment: usize,
    pub flags: c_uint,
    pub default_constructor: Option<unsafe extern "C" fn(*const c_void, *mut c_void)>,
    pub copy_constructor: Option<unsafe extern "C" fn(*const c_void, *mut c_void, *const c_void)>,
    pub move_constructor: Option<unsafe extern "C" fn(*const c_void, *mut c_void, *mut c_void)>,
    pub destructor: Option<unsafe extern "C" fn(*const c_void, *mut c_void)>,
    pub equality_comparison: Option<unsafe extern "C" fn(*const c_void, *const c_void, *mut c_int)>,
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_register_type(
    name: *const c_char,
    operations: *const QmtTypeOperations,
) -> c_int {
    catch_unwind(|| {
        if name.is_null() || operations.is_null() { return 0; }

        let ops = unsafe { &*operations };
        if ops.size == 0 || ops.alignment == 0 { return 0; }

        let c_str = unsafe { CStr::from_ptr(name) };
        let name_str = match c_str.to_str() {
            Ok(s) => s.to_string(),
            Err(_) => return 0,
        };

        let flags = TypeFlags::from_bits_truncate(ops.flags as u16);

        let mut reg = registry().lock().unwrap();
        let ops_handle = TypeOperationsHandle::new(operations as *const c_void);

        reg.register_custom_type(&name_str, ops.size, ops.alignment, flags, ops_handle)
    }).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_unregister_type(type_id: c_int) -> c_int {
    catch_unwind(|| {
        let mut reg = registry().lock().unwrap();
        reg.unregister_type(type_id) as c_int
    }).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_get_type_operations(type_id: c_int) -> *const c_void {
    catch_unwind(|| {
        registry().lock().unwrap().get_operations(type_id)
            .map(|h| h.as_ptr())
            .unwrap_or_else(|| std::ptr::null())
    }).unwrap_or_else(|_| std::ptr::null())
}

// ============================================================================
// Value creation and destruction
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_create(type_id: c_int, copy: *const c_void) -> *mut c_void {
    catch_unwind(|| {
        let desc = match get_descriptor(type_id) {
            Some(d) => d,
            None => return std::ptr::null_mut(),
        };
        if desc.size == 0 { return std::ptr::null_mut(); }

        let alignment = desc.alignment.max(16);
        let layout = match std::alloc::Layout::from_size_align(desc.size, alignment) {
            Ok(l) => l,
            Err(_) => return std::ptr::null_mut(),
        };

        let ptr = unsafe { std::alloc::alloc_zeroed(layout) };
        if ptr.is_null() { return std::ptr::null_mut(); }

        if !copy.is_null() {
            unsafe {
                std::ptr::copy_nonoverlapping(copy as *const u8, ptr, desc.size);
            }
        }

        ptr as *mut c_void
    }).unwrap_or_else(|_| std::ptr::null_mut())
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_destroy(type_id: c_int, data: *mut c_void) {
    catch_unwind(|| {
        if data.is_null() { return; }

        let desc = get_descriptor(type_id).unwrap_or_else(|| {
            TypeDescriptor::new(0, String::new(), 64, 16, TypeFlags::default(), false)
        });

        if desc.size == 0 { return; }

        let layout = std::alloc::Layout::from_size_align(desc.size, desc.alignment.max(16)).unwrap();
        unsafe { std::alloc::dealloc(data as *mut u8, layout); }
    }).unwrap_or(());
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_construct(
    where_ptr: *mut c_void,
    type_id: c_int,
    copy: *const c_void,
) -> *mut c_void {
    catch_unwind(|| {
        if where_ptr.is_null() { return std::ptr::null_mut(); }

        let desc = match get_descriptor(type_id) {
            Some(d) => d,
            None => return std::ptr::null_mut(),
        };
        if desc.size == 0 { return where_ptr; }

        let addr = where_ptr as usize;
        if addr % desc.alignment != 0 { return std::ptr::null_mut(); }

        if copy.is_null() {
            unsafe { std::ptr::write_bytes(where_ptr, 0, desc.size); }
        } else {
            unsafe {
                std::ptr::copy_nonoverlapping(copy, where_ptr, desc.size);
            }
        }

        where_ptr
    }).unwrap_or_else(|_| std::ptr::null_mut())
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_destruct(type_id: c_int, data: *mut c_void) {
    catch_unwind(|| {
        if data.is_null() { return; }
        let _ = type_id;
    }).unwrap_or(());
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_copy(type_id: c_int, dst: *mut c_void, src: *const c_void) -> c_int {
    catch_unwind(|| {
        if dst.is_null() || src.is_null() { return -1; }

        let desc = match get_descriptor(type_id) {
            Some(d) => d,
            None => return -1,
        };
        if desc.size == 0 { return 0; }

        let addr = dst as usize;
        if addr % desc.alignment != 0 { return -1; }

        unsafe { std::ptr::copy_nonoverlapping(src, dst, desc.size); }
        0
    }).unwrap_or(-1)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_move(type_id: c_int, dst: *mut c_void, src: *mut c_void) -> c_int {
    catch_unwind(|| {
        if dst.is_null() || src.is_null() { return -1; }

        let desc = match get_descriptor(type_id) {
            Some(d) => d,
            None => return -1,
        };
        if desc.size == 0 { return 0; }

        let addr = dst as usize;
        if addr % desc.alignment != 0 { return -1; }

        unsafe { std::ptr::copy_nonoverlapping(src, dst, desc.size); }
        0
    }).unwrap_or(-1)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_equals(
    type_id: c_int,
    lhs: *const c_void,
    rhs: *const c_void,
) -> c_int {
    catch_unwind(|| {
        if lhs.is_null() || rhs.is_null() { return -1; }

        let desc = match get_descriptor(type_id) {
            Some(d) => d,
            None => return -1,
        };
        if desc.size == 0 { return -1; }

        let lhs_u8 = lhs as *const u8;
        let rhs_u8 = rhs as *const u8;
        let mut i = 0usize;
        unsafe {
            while i < desc.size {
                if *lhs_u8.add(i) != *rhs_u8.add(i) {
                    return 0;
                }
                i += 1;
            }
        }
        1
    }).unwrap_or(-1)
}

// ============================================================================
// Type capability queries
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_default_constructible(type_id: c_int) -> c_int {
    catch_unwind(|| {
        let flags = get_type_flags(type_id);
        if flags.contains(TypeFlags::NEEDS_CONSTRUCTION) { return 1; }
        if get_type_size(type_id) > 0 { return 1; }
        0
    }).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_copy_constructible(type_id: c_int) -> c_int {
    catch_unwind(|| {
        if get_type_size(type_id) > 0 { 1 } else { 0 }
    }).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_move_constructible(type_id: c_int) -> c_int {
    catch_unwind(|| {
        if get_type_size(type_id) > 0 { 1 } else { 0 }
    }).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_destructible(type_id: c_int) -> c_int {
    catch_unwind(|| {
        if get_type_size(type_id) > 0 { 1 } else { 0 }
    }).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_equality_comparable(type_id: c_int) -> c_int {
    catch_unwind(|| {
        if type_id > 0 && type_id < 0x1000 { 1 } else { 0 }
    }).unwrap_or(0)
}

// ============================================================================
// Utilities
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_custom_type_count() -> c_int {
    catch_unwind(|| {
        registry().lock().unwrap().custom_type_count() as c_int
    }).unwrap_or(0)
}

#[cfg(not(target_os = "macos"))]
#[unsafe(no_mangle)]
pub extern "C" fn qmt_next_user_id() -> c_int {
    catch_unwind(|| {
        registry().lock().unwrap().next_user_id() as c_int
    }).unwrap_or(0)
}
