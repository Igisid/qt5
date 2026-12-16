// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

//! # QVariant — Rust Implementation of Qt 6 QVariant
//!
//! `QVariant` owns the storage for a single type-erased value and delegates
//! all type metadata and value-management operations (construct, copy, move,
//! destroy, compare) to the `QMetaType` registry in [`crate::qmetatype`].
//!
//! ## Storage model
//!
//! Every valid variant owns one heap allocation whose size and alignment are
//! taken from the authoritative `QMetaType` descriptor. The value is
//! constructed in place through the type's registered operation callbacks.
//! This works uniformly for scalar, trivial, non-trivial and over-aligned
//! types.
//!
//! Variants are deep-copied: copies own independent storage and there is no
//! copy-on-write shared block. Consequently `isDetached()` is always true and
//! `detach()` is a no-op. This is an intentional implementation choice that
//! preserves observable value semantics.
//!
//! The `is_null` flag is stored explicitly, because `QVariant(QMetaType(Int))`
//! is a valid, typed null variant that still contains a default-constructed
//! value (`0`) and therefore has non-null `constData()`.

use crate::qmetatype::{
    self, get_descriptor, is_copy_constructible, is_default_constructible, is_destructible,
    is_move_constructible, is_type_registered, type_ids, TypeFlags,
};
use std::alloc::{alloc, dealloc, Layout};
use std::os::raw::c_void;
use std::ptr::NonNull;

/// Scratch storage exposed by `constData()`/`data()` for an invalid variant.
///
/// Real Qt's `QVariant::Private` has inline storage and returns a non-null
/// pointer from `constData()` even for an invalid variant. Mirroring that
/// keeps `data()`/`constData()` behavior consistent without special-casing
/// null pointers in callers.
#[repr(align(16))]
struct Scratch([u8; 24]);

impl Scratch {
    fn zeroed() -> Self {
        Self([0; 24])
    }
}

/// Owned heap storage for one value of `type_id`.
struct ValueStorage {
    ptr: NonNull<u8>,
    type_id: i32,
    size: usize,
    alignment: usize,
}

impl ValueStorage {
    fn allocate_layout(type_id: i32) -> Result<(Layout, usize, usize), ()> {
        let desc = get_descriptor(type_id).ok_or(())?;
        if desc.size == 0 || !desc.alignment.is_power_of_two() {
            return Err(());
        }
        let layout = Layout::from_size_align(desc.size, desc.alignment).map_err(|_| ())?;
        Ok((layout, desc.size, desc.alignment))
    }

    fn new(type_id: i32, copy: Option<*const c_void>) -> Result<Self, ()> {
        let (layout, size, alignment) = Self::allocate_layout(type_id)?;

        // Mirrors Qt's isValidMetaTypeForVariant: every stored value must be
        // copy-constructible and destructible (QVariant itself is copyable).
        if !is_copy_constructible(type_id) || !is_destructible(type_id) {
            return Err(());
        }
        if copy.is_none() && !is_default_constructible(type_id) {
            return Err(());
        }

        let raw = unsafe { alloc(layout) };
        let ptr = NonNull::new(raw).ok_or(())?;
        let result = unsafe { qmetatype::construct_at(type_id, ptr.as_ptr() as *mut c_void, copy) };
        if result.is_err() {
            unsafe { dealloc(ptr.as_ptr(), layout) };
            return Err(());
        }
        Ok(Self {
            ptr,
            type_id,
            size,
            alignment,
        })
    }

    fn new_move(type_id: i32, src: *mut c_void) -> Result<Self, ()> {
        if src.is_null() {
            return Err(());
        }
        let (layout, size, alignment) = Self::allocate_layout(type_id)?;

        if !is_copy_constructible(type_id) || !is_destructible(type_id) {
            return Err(());
        }
        if !is_move_constructible(type_id) {
            return Err(());
        }

        let raw = unsafe { alloc(layout) };
        let ptr = NonNull::new(raw).ok_or(())?;
        let result =
            unsafe { qmetatype::move_construct_at(type_id, ptr.as_ptr() as *mut c_void, src) };
        if result.is_err() {
            unsafe { dealloc(ptr.as_ptr(), layout) };
            return Err(());
        }
        Ok(Self {
            ptr,
            type_id,
            size,
            alignment,
        })
    }

    fn ptr(&self) -> *mut c_void {
        self.ptr.as_ptr() as *mut c_void
    }
}

impl Drop for ValueStorage {
    fn drop(&mut self) {
        unsafe {
            let layout = Layout::from_size_align_unchecked(self.size, self.alignment);
            let _ = qmetatype::destruct_at(self.type_id, self.ptr.as_ptr() as *mut c_void);
            dealloc(self.ptr.as_ptr(), layout);
        }
    }
}

/// Rust-owned Qt 6-compatible variant value.
pub struct QVariant {
    type_id: i32,
    is_null: bool,
    storage: Option<ValueStorage>,
    scratch: Scratch,
}

// SAFETY: QVariant uniquely owns its heap allocation and the C++ operations
// callbacks are immutable process-lifetime tables. Moving a variant across
// threads transfers ownership; concurrent access still requires external
// synchronization as with Qt values.
unsafe impl Send for QVariant {}

impl QVariant {
    /// Create an invalid variant (`QMetaType::UnknownType`, `isNull() == true`).
    pub fn new() -> Self {
        Self {
            type_id: 0,
            is_null: true,
            storage: None,
            scratch: Scratch::zeroed(),
        }
    }

    /// Create a variant of `type_id`, copying `*copy` if non-null or
    /// default-constructing when `copy` is null.
    ///
    /// Returns an invalid variant if the type is unknown/unregistered, has
    /// zero size, lacks the required capabilities, or construction fails.
    ///
    /// # Safety
    /// If `copy` is non-null it must point to a live value of `type_id`.
    pub unsafe fn from_meta_type(type_id: i32, copy: Option<*const c_void>) -> Self {
        if type_id == 0 {
            return Self::new();
        }
        let Some(desc) = get_descriptor(type_id) else {
            return Self::new();
        };
        if desc.size == 0 {
            return Self::new();
        }
        let storage = match ValueStorage::new(type_id, copy) {
            Ok(s) => s,
            Err(()) => return Self::new(),
        };
        let is_null = copy.is_none() || type_id == type_ids::NULLPTR;
        Self {
            type_id,
            is_null,
            storage: Some(storage),
            scratch: Scratch::zeroed(),
        }
    }

    /// Create a variant by move-constructing from `*src`, which is left in a
    /// valid but unspecified (moved-from) state.
    ///
    /// # Safety
    /// `src` must point to a live value of `type_id` whose move construction
    /// through the registered operations is valid.
    pub unsafe fn from_meta_type_move(type_id: i32, src: *mut c_void) -> Self {
        if type_id == 0 {
            return Self::new();
        }
        let Some(desc) = get_descriptor(type_id) else {
            return Self::new();
        };
        if desc.size == 0 {
            return Self::new();
        }
        let storage = match ValueStorage::new_move(type_id, src) {
            Ok(s) => s,
            Err(()) => return Self::new(),
        };
        let is_null = type_id == type_ids::NULLPTR;
        Self {
            type_id,
            is_null,
            storage: Some(storage),
            scratch: Scratch::zeroed(),
        }
    }

    /// Deep-copy the variant. Falls back to an invalid variant if copying fails.
    pub fn clone_variant(&self) -> Self {
        self.try_clone().unwrap_or_else(|_| Self::new())
    }

    fn try_clone(&self) -> Result<Self, ()> {
        if self.type_id == 0 || self.storage.is_none() {
            return Ok(Self::new());
        }
        let storage = ValueStorage::new(self.type_id, Some(self.const_data()))?;
        Ok(Self {
            type_id: self.type_id,
            is_null: self.is_null,
            storage: Some(storage),
            scratch: Scratch::zeroed(),
        })
    }

    /// Reset to the invalid, null state and release any owned value.
    pub fn clear(&mut self) {
        *self = Self::new();
    }

    /// Type ID stored in the variant, or 0 if invalid.
    pub fn type_id(&self) -> i32 {
        self.type_id
    }

    /// True if the variant holds a valid registered type.
    pub fn is_valid(&self) -> bool {
        self.type_id != 0
    }

    /// True if the variant is invalid, a typed null, or holds a null pointer.
    pub fn is_null(&self) -> bool {
        if self.type_id == 0 || self.is_null {
            return true;
        }
        match get_descriptor(self.type_id) {
            Some(desc) if desc.flags.contains(TypeFlags::IS_POINTER) => {
                let ptr = unsafe { std::ptr::read_unaligned(self.const_data() as *const usize) };
                ptr == 0
            }
            Some(_) => false,
            None => true,
        }
    }

    /// Pointer to the contained value (or scratch storage for invalid). Never
    /// null for a live `QVariant` object.
    pub fn const_data(&self) -> *const c_void {
        match &self.storage {
            Some(storage) => storage.ptr() as *const c_void,
            None => self.scratch.0.as_ptr() as *const c_void,
        }
    }

    /// Mutable pointer to the contained value. Clears the null flag, matching
    /// Qt's `QVariant::data()` semantics (the caller is expected to write a
    /// value through it).
    pub fn data_mut(&mut self) -> *mut c_void {
        self.is_null = false;
        match &self.storage {
            Some(storage) => storage.ptr(),
            None => self.scratch.0.as_mut_ptr() as *mut c_void,
        }
    }

    /// Our value semantics are always deep-owned, so a variant is always
    /// detached from any other variant.
    pub fn is_detached(&self) -> bool {
        true
    }

    /// No-op: variants never share storage in this implementation.
    pub fn detach(&mut self) {}

    /// Qt-compatible equality:
    /// - two invalid variants compare equal;
    /// - same type: delegate to `QMetaType` equality operations;
    /// - different numeric built-in types: numeric comparison with C++-like
    ///   promotion (no conversion is performed or stored).
    pub fn equals(&self, other: &Self) -> bool {
        if self.type_id != other.type_id {
            return numeric_equals(self, other);
        }
        // For historical reasons: QVariant() == QVariant()
        if self.type_id == 0 {
            return true;
        }
        let Some(_) = self.storage else { return false };
        let Some(_) = other.storage else { return false };
        unsafe { qmetatype::equals_at(self.type_id, self.const_data(), other.const_data()) }
            .unwrap_or(false)
    }

    /// True when `target_type_id` is a valid registered type and conversion
    /// from the current type is supported.
    ///
    /// Without a QMetaType converter registry, only identity conversion
    /// (same valid type) is supported. Invalid source/target types are false.
    pub fn can_convert(&self, target_type_id: i32) -> bool {
        if self.type_id == 0 || target_type_id == 0 {
            return false;
        }
        if !is_type_registered(target_type_id) {
            return false;
        }
        self.type_id == target_type_id
    }

    /// Attempt to convert the variant to `target_type_id`.
    ///
    /// Same-type conversion succeeds and leaves the value unchanged (matching
    /// Qt). Cross-type conversion has no converter support yet: as in Qt, the
    /// variant is replaced by a cleared/null variant of the target type when
    /// that target is valid and default-constructible, and `false` is
    /// returned.
    pub fn convert(&mut self, target_type_id: i32) -> bool {
        if self.type_id == target_type_id {
            return target_type_id != 0 && is_type_registered(target_type_id);
        }
        *self = unsafe { Self::from_meta_type(target_type_id, None) };
        false
    }
}

impl Default for QVariant {
    fn default() -> Self {
        Self::new()
    }
}

// ============================================================================
// Numeric cross-type equality (matches QVariant::equals promotion rules)
// ============================================================================

fn is_numeric_type(type_id: i32) -> bool {
    matches!(
        type_id,
        type_ids::BOOL
            | type_ids::INT
            | type_ids::UINT
            | type_ids::LONG_LONG
            | type_ids::U_LONG_LONG
            | type_ids::DOUBLE
            | type_ids::FLOAT
            | type_ids::LONG
            | type_ids::U_LONG
            | type_ids::SHORT
            | type_ids::U_SHORT
            | type_ids::CHAR
            | type_ids::SCHAR
            | type_ids::U_CHAR
            | type_ids::CHAR16
            | type_ids::CHAR32
    )
}

fn is_floating_type(type_id: i32) -> bool {
    matches!(type_id, type_ids::DOUBLE | type_ids::FLOAT)
}

fn type_size(type_id: i32) -> usize {
    match type_id {
        type_ids::BOOL => std::mem::size_of::<bool>(),
        type_ids::INT => std::mem::size_of::<std::ffi::c_int>(),
        type_ids::UINT => std::mem::size_of::<std::ffi::c_uint>(),
        type_ids::LONG_LONG => std::mem::size_of::<std::ffi::c_longlong>(),
        type_ids::U_LONG_LONG => std::mem::size_of::<std::ffi::c_ulonglong>(),
        type_ids::DOUBLE => std::mem::size_of::<f64>(),
        type_ids::FLOAT => std::mem::size_of::<f32>(),
        type_ids::LONG => std::mem::size_of::<std::ffi::c_long>(),
        type_ids::U_LONG => std::mem::size_of::<std::ffi::c_ulong>(),
        type_ids::SHORT => std::mem::size_of::<std::ffi::c_short>(),
        type_ids::U_SHORT => std::mem::size_of::<std::ffi::c_ushort>(),
        type_ids::CHAR => 1,
        type_ids::SCHAR => 1,
        type_ids::U_CHAR => 1,
        type_ids::CHAR16 => 2,
        type_ids::CHAR32 => 4,
        _ => 0,
    }
}

fn is_unsigned_integral_for_promotion(type_id: i32) -> bool {
    matches!(
        type_id,
        type_ids::U_LONG_LONG | type_ids::U_LONG | type_ids::UINT | type_ids::CHAR32
    )
}

/// Read numeric value as `i64` bit pattern following Qt's qConvertToNumber.
unsafe fn to_qlonglong(type_id: i32, ptr: *const c_void) -> i64 {
    macro_rules! read_signed {
        ($ty:ty) => {
            std::ptr::read_unaligned(ptr as *const $ty) as i64
        };
    }
    macro_rules! read_unsigned_bits {
        ($ty:ty) => {
            std::ptr::read_unaligned(ptr as *const $ty) as u64 as i64
        };
    }
    match type_id {
        type_ids::BOOL => (*(ptr as *const u8) != 0) as i64,
        type_ids::INT => read_signed!(std::ffi::c_int),
        type_ids::LONG_LONG => read_signed!(std::ffi::c_longlong),
        type_ids::LONG => read_signed!(std::ffi::c_long),
        type_ids::SHORT => read_signed!(std::ffi::c_short),
        type_ids::CHAR => read_signed!(std::ffi::c_char),
        type_ids::SCHAR => read_signed!(std::ffi::c_schar),
        type_ids::UINT => read_unsigned_bits!(std::ffi::c_uint),
        type_ids::U_LONG_LONG => read_unsigned_bits!(std::ffi::c_ulonglong),
        type_ids::U_LONG => read_unsigned_bits!(std::ffi::c_ulong),
        type_ids::U_SHORT => read_unsigned_bits!(std::ffi::c_ushort),
        type_ids::U_CHAR => read_unsigned_bits!(std::ffi::c_uchar),
        type_ids::CHAR16 => read_unsigned_bits!(u16),
        type_ids::CHAR32 => read_unsigned_bits!(u32),
        _ => 0,
    }
}

unsafe fn to_f64(type_id: i32, ptr: *const c_void) -> f64 {
    macro_rules! read_signed {
        ($ty:ty) => {
            std::ptr::read_unaligned(ptr as *const $ty) as f64
        };
    }
    macro_rules! read_unsigned {
        ($ty:ty) => {
            std::ptr::read_unaligned(ptr as *const $ty) as f64
        };
    }
    match type_id {
        type_ids::DOUBLE => std::ptr::read_unaligned(ptr as *const f64),
        type_ids::FLOAT => std::ptr::read_unaligned(ptr as *const f32) as f64,
        type_ids::BOOL => (*(ptr as *const u8) != 0) as i32 as f64,
        type_ids::INT => read_signed!(std::ffi::c_int),
        type_ids::LONG_LONG => read_signed!(std::ffi::c_longlong),
        type_ids::LONG => read_signed!(std::ffi::c_long),
        type_ids::SHORT => read_signed!(std::ffi::c_short),
        type_ids::CHAR => read_signed!(std::ffi::c_char),
        type_ids::SCHAR => read_signed!(std::ffi::c_schar),
        type_ids::UINT => read_unsigned!(std::ffi::c_uint),
        type_ids::U_LONG_LONG => read_unsigned!(std::ffi::c_ulonglong),
        type_ids::U_LONG => read_unsigned!(std::ffi::c_ulong),
        type_ids::U_SHORT => read_unsigned!(std::ffi::c_ushort),
        type_ids::U_CHAR => read_unsigned!(std::ffi::c_uchar),
        type_ids::CHAR16 => read_unsigned!(u16),
        type_ids::CHAR32 => read_unsigned!(u32),
        _ => 0.0,
    }
}

fn numeric_equals(lhs: &QVariant, rhs: &QVariant) -> bool {
    if lhs.type_id == 0 || rhs.type_id == 0 {
        return false;
    }
    if !is_numeric_type(lhs.type_id) || !is_numeric_type(rhs.type_id) {
        return false;
    }
    if lhs.storage.is_none() || rhs.storage.is_none() {
        return false;
    }
    let t1 = lhs.type_id;
    let t2 = rhs.type_id;
    unsafe {
        if is_floating_type(t1) || is_floating_type(t2) {
            return to_f64(t1, lhs.const_data()) == to_f64(t2, rhs.const_data());
        }

        let is_unsigned1 = is_unsigned_integral_for_promotion(t1);
        let is_unsigned2 = is_unsigned_integral_for_promotion(t2);
        let int_size = std::mem::size_of::<std::ffi::c_int>();
        let size1 = type_size(t1);
        let size2 = type_size(t2);

        // Integral promotions: the target category determines which bit
        // reinterpretation Qt applies after promoting both values.
        let chosen = if (is_unsigned1 && size1 > int_size) || (is_unsigned2 && size2 > int_size) {
            type_ids::U_LONG_LONG
        } else if size1 > int_size || size2 > int_size {
            type_ids::LONG_LONG
        } else if is_unsigned1 || is_unsigned2 {
            type_ids::UINT
        } else {
            type_ids::INT
        };

        let l1 = to_qlonglong(t1, lhs.const_data());
        let l2 = to_qlonglong(t2, rhs.const_data());
        match chosen {
            type_ids::U_LONG_LONG => (l1 as u64) == (l2 as u64),
            type_ids::LONG_LONG => l1 == l2,
            type_ids::UINT => (l1 as u32) == (l2 as u32),
            _ => (l1 as i32) == (l2 as i32),
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_invalid_variant() {
        let v = QVariant::new();
        assert!(!v.is_valid());
        assert!(v.is_null());
        assert_eq!(v.type_id(), 0);
        assert!(!v.const_data().is_null());
        assert!(v.is_detached());
    }

    #[test]
    fn test_int_variant_and_null_flags() {
        let value: std::ffi::c_int = 42;
        let v = unsafe {
            QVariant::from_meta_type(type_ids::INT, Some(&value as *const _ as *const c_void))
        };
        assert!(v.is_valid());
        assert!(!v.is_null());
        assert_eq!(v.type_id(), type_ids::INT);
        assert_eq!(unsafe { *(v.const_data() as *const std::ffi::c_int) }, 42);

        let typed_null = unsafe { QVariant::from_meta_type(type_ids::INT, None) };
        assert!(typed_null.is_valid());
        assert!(typed_null.is_null());
        assert_eq!(
            unsafe { *(typed_null.const_data() as *const std::ffi::c_int) },
            0
        );
        assert_eq!(typed_null.type_id(), type_ids::INT);
    }

    #[test]
    fn test_clone_is_independent() {
        let value: std::ffi::c_int = 7;
        let mut v = unsafe {
            QVariant::from_meta_type(type_ids::INT, Some(&value as *const _ as *const c_void))
        };
        let copy = v.clone_variant();
        assert_ne!(v.const_data(), copy.const_data());
        assert!(v.equals(&copy));
        let p = v.data_mut() as *mut std::ffi::c_int;
        unsafe { *p = 9 };
        assert!(!v.equals(&copy));
        assert_eq!(unsafe { *(copy.const_data() as *const std::ffi::c_int) }, 7);
    }

    #[test]
    fn test_typed_null_data_clears_null() {
        let mut v = unsafe { QVariant::from_meta_type(type_ids::INT, None) };
        assert!(v.is_null());
        let p = v.data_mut() as *mut std::ffi::c_int;
        assert!(!v.is_null());
        unsafe { *p = 3 };
        assert_eq!(unsafe { *(v.const_data() as *const std::ffi::c_int) }, 3);
    }

    #[test]
    fn test_pointer_null_and_non_null() {
        let null_ptr: *mut c_void = std::ptr::null_mut();
        let v = unsafe {
            QVariant::from_meta_type(
                type_ids::VOID_STAR,
                Some(&null_ptr as *const _ as *const c_void),
            )
        };
        assert!(v.is_valid());
        assert!(v.is_null());
        let some_ptr: *mut c_void = 1 as *mut c_void;
        let v2 = unsafe {
            QVariant::from_meta_type(
                type_ids::VOID_STAR,
                Some(&some_ptr as *const _ as *const c_void),
            )
        };
        assert!(!v2.is_null());
    }

    #[test]
    fn test_equals_same_and_cross_numeric() {
        let one: std::ffi::c_int = 1;
        let one_d: f64 = 1.0;
        let one_ll: i64 = 1;
        let a = unsafe {
            QVariant::from_meta_type(type_ids::INT, Some(&one as *const _ as *const c_void))
        };
        let b = unsafe {
            QVariant::from_meta_type(type_ids::DOUBLE, Some(&one_d as *const _ as *const c_void))
        };
        let c = unsafe {
            QVariant::from_meta_type(
                type_ids::LONG_LONG,
                Some(&one_ll as *const _ as *const c_void),
            )
        };
        assert!(a.equals(&b));
        assert!(b.equals(&c));
        assert!(a.equals(&c));
        assert!(a.equals(&a.clone_variant()));

        let nan: f64 = f64::NAN;
        let n1 = unsafe {
            QVariant::from_meta_type(type_ids::DOUBLE, Some(&nan as *const _ as *const c_void))
        };
        assert!(!n1.equals(&n1.clone_variant()));

        let neg_zero: f64 = -0.0;
        let zero: f64 = 0.0;
        let z1 = unsafe {
            QVariant::from_meta_type(
                type_ids::DOUBLE,
                Some(&neg_zero as *const _ as *const c_void),
            )
        };
        let z2 = unsafe {
            QVariant::from_meta_type(type_ids::DOUBLE, Some(&zero as *const _ as *const c_void))
        };
        assert!(z1.equals(&z2));
        assert!(!a.equals(&QVariant::new()));
        assert!(QVariant::new().equals(&QVariant::new()));
    }

    #[test]
    fn test_convert_identity_and_clear_on_failure() {
        let v_val: std::ffi::c_int = 5;
        let mut v = unsafe {
            QVariant::from_meta_type(type_ids::INT, Some(&v_val as *const _ as *const c_void))
        };
        assert!(v.can_convert(type_ids::INT));
        assert!(!v.can_convert(type_ids::DOUBLE));
        assert!(!v.can_convert(999_999));
        assert!(v.convert(type_ids::INT));
        assert_eq!(v.type_id(), type_ids::INT);
        assert_eq!(unsafe { *(v.const_data() as *const std::ffi::c_int) }, 5);

        assert!(!v.convert(type_ids::DOUBLE));
        assert!(v.is_valid());
        assert!(v.is_null());
        assert_eq!(v.type_id(), type_ids::DOUBLE);
        assert_eq!(unsafe { *(v.const_data() as *const f64) }, 0.0);

        // Invalid source/target conversion semantics.
        let mut invalid = QVariant::new();
        assert!(!invalid.can_convert(type_ids::INT));
        assert!(!invalid.convert(type_ids::INT));
        assert!(invalid.is_valid());
        assert!(invalid.is_null());
        assert_eq!(invalid.type_id(), type_ids::INT);
    }

    #[test]
    fn test_clear() {
        let value: std::ffi::c_int = 1;
        let mut v = unsafe {
            QVariant::from_meta_type(type_ids::INT, Some(&value as *const _ as *const c_void))
        };
        v.clear();
        assert!(!v.is_valid());
        assert!(v.is_null());
        assert_eq!(v.type_id(), 0);
    }
}
