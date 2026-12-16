// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

//! # QMetaType C ABI Exports
//!
//! This module exports QMetaType functionality via C-compatible functions.
//! All functions are panic-safe — Rust panics are caught and converted to error statuses.

use crate::qmetatype::{
    self, find_type_by_name, get_descriptor, get_type_alignment, get_type_flags, get_type_size,
    init_registry, is_type_registered, lock_registry, QmtTypeOperations, TypeDescriptor, TypeFlags,
    TypeOperationsHandle,
};
use std::collections::HashMap;
use std::ffi::{CStr, CString};
use std::os::raw::{c_char, c_int, c_uint, c_void};
use std::panic::catch_unwind;
use std::sync::{Mutex, OnceLock};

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
// Stable C descriptor / name cache
// ============================================================================
//
// The C++ layer receives borrowed pointers. Returning freshly allocated
// CStrings on each call would leak on every query, so descriptors are kept in
// stable boxes and replaced only when the registry metadata actually changes.
// Every historical version stays alive so pointers previously returned to C++
// remain valid.

struct CachedDescriptor {
    desc: QmtDescriptor,
    _name: CString,
}

// SAFETY: `desc.name` points into `_name`'s immutable heap buffer, which is
// owned by the same boxed entry and never mutated after construction.
unsafe impl Send for CachedDescriptor {}
unsafe impl Sync for CachedDescriptor {}

struct DescriptorCache {
    current: HashMap<i32, usize>,
    versions: Vec<Box<CachedDescriptor>>,
}

static DESCRIPTOR_CACHE: OnceLock<Mutex<DescriptorCache>> = OnceLock::new();

fn descriptor_cache() -> &'static Mutex<DescriptorCache> {
    DESCRIPTOR_CACHE.get_or_init(|| {
        Mutex::new(DescriptorCache {
            current: HashMap::new(),
            versions: Vec::new(),
        })
    })
}

fn cached_descriptor(d: &TypeDescriptor) -> *const QmtDescriptor {
    let name = match CString::new(d.name.as_str()) {
        Ok(n) => n,
        Err(_) => return std::ptr::null(),
    };
    let Ok(mut cache) = descriptor_cache().lock() else {
        return std::ptr::null();
    };
    if let Some(&idx) = cache.current.get(&d.type_id) {
        let existing = &cache.versions[idx];
        if existing.desc.type_id == d.type_id
            && existing.desc.size == d.size
            && existing.desc.alignment == d.alignment
            && existing.desc.flags == d.flags.bits() as c_uint
            && existing.desc.is_registered == if d.is_registered { 1 } else { 0 }
            && existing._name.as_bytes() == name.as_bytes()
        {
            return &existing.desc as *const QmtDescriptor;
        }
    }
    let desc = QmtDescriptor {
        type_id: d.type_id,
        name: name.as_ptr(),
        size: d.size,
        alignment: d.alignment,
        flags: d.flags.bits() as c_uint,
        is_registered: if d.is_registered { 1 } else { 0 },
    };
    let entry = Box::new(CachedDescriptor { desc, _name: name });
    let idx = cache.versions.len();
    cache.versions.push(entry);
    cache.current.insert(d.type_id, idx);
    // The Box allocation is stable even when the Vec reallocates.
    &cache.versions[idx].desc as *const QmtDescriptor
}

// ============================================================================
// Registry initialization
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_init_registry() {
    let _ = catch_unwind(|| init_registry());
}

// ============================================================================
// Type lookup
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_descriptor(type_id: c_int) -> *const QmtDescriptor {
    catch_unwind(|| match get_descriptor(type_id) {
        Some(d) => cached_descriptor(&d),
        None => std::ptr::null(),
    })
    .unwrap_or_else(|_| std::ptr::null())
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_type_name(type_id: c_int) -> *const c_char {
    catch_unwind(|| match get_descriptor(type_id) {
        Some(d) => {
            let ptr = cached_descriptor(&d);
            if ptr.is_null() {
                std::ptr::null()
            } else {
                unsafe { (*ptr).name }
            }
        }
        None => std::ptr::null(),
    })
    .unwrap_or_else(|_| std::ptr::null())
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
    catch_unwind(|| is_type_registered(type_id) as c_int).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_from_name(name: *const c_char) -> c_int {
    catch_unwind(|| {
        if name.is_null() {
            return 0;
        }
        let c_str = unsafe { CStr::from_ptr(name) };
        match c_str.to_str() {
            Ok(name_str) => find_type_by_name(name_str).unwrap_or(0),
            Err(_) => 0,
        }
    })
    .unwrap_or(0)
}

// ============================================================================
// Type registration
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_register_type(
    name: *const c_char,
    operations: *const QmtTypeOperations,
) -> c_int {
    catch_unwind(|| {
        if name.is_null() || operations.is_null() {
            return 0;
        }

        let ops = unsafe { &*operations };
        if ops.size == 0 || ops.alignment == 0 || !(ops.alignment as usize).is_power_of_two() {
            return 0;
        }

        let c_str = unsafe { CStr::from_ptr(name) };
        let name_str = match c_str.to_str() {
            Ok(s) => s.to_string(),
            Err(_) => return 0,
        };

        let flags = TypeFlags::from_bits_truncate(ops.flags as u16);
        let ops_handle = TypeOperationsHandle::new(operations as *const c_void);

        let mut reg = lock_registry();
        reg.register_custom_type(
            &name_str,
            ops.size as usize,
            ops.alignment as usize,
            flags,
            ops_handle,
        )
    })
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_unregister_type(type_id: c_int) -> c_int {
    catch_unwind(|| {
        let mut reg = lock_registry();
        reg.unregister_type(type_id) as c_int
    })
    .unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_get_type_operations(type_id: c_int) -> *const c_void {
    catch_unwind(|| {
        lock_registry()
            .get_operations(type_id)
            .map(|h| h.as_ptr())
            .unwrap_or(std::ptr::null())
    })
    .unwrap_or_else(|_| std::ptr::null())
}

// ============================================================================
// Value creation and destruction
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_create(type_id: c_int, copy: *const c_void) -> *mut c_void {
    catch_unwind(|| {
        let Some(desc) = get_descriptor(type_id) else {
            return std::ptr::null_mut();
        };
        if !desc.is_registered || desc.size == 0 {
            return std::ptr::null_mut();
        }

        let alignment = desc.alignment.max(1);
        let layout = match std::alloc::Layout::from_size_align(desc.size, alignment) {
            Ok(l) => l,
            Err(_) => return std::ptr::null_mut(),
        };

        let ptr = unsafe { std::alloc::alloc(layout) };
        if ptr.is_null() {
            return std::ptr::null_mut();
        }

        let copy_opt = if copy.is_null() { None } else { Some(copy) };
        if unsafe { qmetatype::construct_at(type_id, ptr as *mut c_void, copy_opt) }.is_err() {
            unsafe { std::alloc::dealloc(ptr, layout) };
            return std::ptr::null_mut();
        }

        ptr as *mut c_void
    })
    .unwrap_or_else(|_| std::ptr::null_mut())
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_destroy(type_id: c_int, data: *mut c_void) {
    catch_unwind(|| {
        if data.is_null() {
            return;
        }
        let Some(desc) = get_descriptor(type_id) else {
            return;
        };
        if !desc.is_registered || desc.size == 0 {
            return;
        }
        let alignment = desc.alignment.max(1);
        let Ok(layout) = std::alloc::Layout::from_size_align(desc.size, alignment) else {
            return;
        };
        let _ = unsafe { qmetatype::destruct_at(type_id, data) };
        unsafe { std::alloc::dealloc(data as *mut u8, layout) };
    })
    .unwrap_or(())
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_construct(
    where_ptr: *mut c_void,
    type_id: c_int,
    copy: *const c_void,
) -> *mut c_void {
    catch_unwind(|| {
        if where_ptr.is_null() {
            return std::ptr::null_mut();
        }
        let copy_opt = if copy.is_null() { None } else { Some(copy) };
        match unsafe { qmetatype::construct_at(type_id, where_ptr, copy_opt) } {
            Ok(()) => where_ptr,
            Err(()) => std::ptr::null_mut(),
        }
    })
    .unwrap_or_else(|_| std::ptr::null_mut())
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_destruct(type_id: c_int, data: *mut c_void) {
    catch_unwind(|| {
        if data.is_null() {
            return;
        }
        let _ = unsafe { qmetatype::destruct_at(type_id, data) };
    })
    .unwrap_or(())
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_copy(type_id: c_int, dst: *mut c_void, src: *const c_void) -> c_int {
    catch_unwind(|| {
        if dst.is_null() || src.is_null() {
            return -1;
        }
        match unsafe { qmetatype::construct_at(type_id, dst, Some(src)) } {
            Ok(()) => 0,
            Err(()) => -1,
        }
    })
    .unwrap_or(-1)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_move(type_id: c_int, dst: *mut c_void, src: *mut c_void) -> c_int {
    catch_unwind(|| {
        if dst.is_null() || src.is_null() {
            return -1;
        }
        match unsafe { qmetatype::move_construct_at(type_id, dst, src) } {
            Ok(()) => 0,
            Err(()) => -1,
        }
    })
    .unwrap_or(-1)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_equals(type_id: c_int, lhs: *const c_void, rhs: *const c_void) -> c_int {
    catch_unwind(|| {
        if lhs.is_null() || rhs.is_null() {
            return -1;
        }
        match unsafe { qmetatype::equals_at(type_id, lhs, rhs) } {
            Some(true) => 1,
            Some(false) => 0,
            None => -1,
        }
    })
    .unwrap_or(-1)
}

// ============================================================================
// Type capability queries
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_default_constructible(type_id: c_int) -> c_int {
    catch_unwind(|| qmetatype::is_default_constructible(type_id) as c_int).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_copy_constructible(type_id: c_int) -> c_int {
    catch_unwind(|| qmetatype::is_copy_constructible(type_id) as c_int).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_move_constructible(type_id: c_int) -> c_int {
    catch_unwind(|| qmetatype::is_move_constructible(type_id) as c_int).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_destructible(type_id: c_int) -> c_int {
    catch_unwind(|| qmetatype::is_destructible(type_id) as c_int).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_is_equality_comparable(type_id: c_int) -> c_int {
    catch_unwind(|| qmetatype::is_equality_comparable(type_id) as c_int).unwrap_or(0)
}

// ============================================================================
// Utilities
// ============================================================================

#[unsafe(no_mangle)]
pub extern "C" fn qmt_custom_type_count() -> c_int {
    catch_unwind(|| lock_registry().custom_type_count() as c_int).unwrap_or(0)
}

#[unsafe(no_mangle)]
pub extern "C" fn qmt_next_user_id() -> c_int {
    catch_unwind(|| lock_registry().next_user_id() as c_int).unwrap_or(0)
}
