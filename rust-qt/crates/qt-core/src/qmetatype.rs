// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

//! # QMetaType — Rust Implementation of Qt 6 QMetaType
//!
//! This module implements the foundational type registry for Qt 6 meta-type system.
//!
//! ## Architecture
//!
//! The Rust implementation owns the central type registry. C++ provides template-based
//! adapters that supply type-specific operations (construction, destruction, copy, move)
//! to Rust via C-compatible function pointers.
//!
//! ## Memory Model
//!
//! - **Storage allocation**: Caller provides storage (via `create` or `construct`)
//! - **Construction**: C++ callbacks perform placement-new on caller-allocated storage
//! - **Destruction**: C++ callbacks destroy objects in caller-provided storage
//! - **Ownership**: Rust owns the registry metadata; C++ owns the registered type operations
//! - **Alignment**: All allocations respect type alignment requirements

use crate::qbytearray::QByteArray;
use bitflags::bitflags;
use std::collections::HashMap;
use std::os::raw::c_void;
use std::sync::{Mutex, OnceLock};

// ============================================================================
// TypeFlags — bit flags describing type capabilities
// ============================================================================

bitflags! {
    #[repr(transparent)]
    #[derive(Copy, Clone, Default, Debug, PartialEq, Eq)]
    pub struct TypeFlags: u16 {
        /// Type has a non-trivial default constructor
        const NEEDS_CONSTRUCTION       = 0x0001;
        /// Type has a non-trivial destructor
        const NEEDS_DESTRUCTION        = 0x0002;
        /// Instance can be safely moved with memcpy to a different memory location
        const RELOCATABLE_TYPE         = 0x0004;
        /// Pointer to a class derived from QObject
        const POINTER_TO_QOBJECT       = 0x0008;
        /// This type is an enumeration
        const IS_ENUMERATION           = 0x0010;
        /// QSharedPointer to QObject
        const SHARED_POINTER_TO_QOBJECT = 0x0020;
        /// QWeakPointer to QObject
        const WEAK_POINTER_TO_QOBJECT  = 0x0040;
        /// QPointer to QObject
        const TRACKING_POINTER_TO_QOBJECT = 0x0080;
        /// Unsigned enumeration
        const IS_UNSIGNED_ENUMERATION  = 0x0100;
        /// Type is a Q_GADGET
        const IS_GADGET                = 0x0200;
        /// Pointer to a Q_GADGET
        const POINTER_TO_GADGET        = 0x0400;
        /// This type is a pointer
        const IS_POINTER               = 0x0800;
        /// QQmlListProperty<T>
        const IS_QML_LIST              = 0x1000;
        /// Const-qualified type
        const IS_CONST                 = 0x2000;
        /// Non-trivial copy constructor (since Qt 6.5)
        const NEEDS_COPY_CONSTRUCTION  = 0x4000;
        /// Non-trivial move constructor (since Qt 6.5)
        const NEEDS_MOVE_CONSTRUCTION  = 0x8000;
    }
}

// ============================================================================
// Built-in Type IDs — match Qt 6 development branch exactly
// ============================================================================

/// Built-in type identifiers matching Qt 6 qmetatype.h exactly.
pub mod type_ids {
    pub const UNKNOWN_TYPE: i32 = 0;
    pub const BOOL: i32 = 1;
    pub const INT: i32 = 2;
    pub const UINT: i32 = 3;
    pub const LONG_LONG: i32 = 4;
    pub const U_LONG_LONG: i32 = 5;
    pub const DOUBLE: i32 = 6;
    pub const QCHAR: i32 = 7;
    pub const QVARIANT_MAP: i32 = 8;
    pub const QVARIANT_LIST: i32 = 9;
    pub const QSTRING: i32 = 10;
    pub const QSTRING_LIST: i32 = 11;
    pub const QBYTEARRAY: i32 = 12;
    pub const QBITARRAY: i32 = 13;
    pub const QDATE: i32 = 14;
    pub const QTIME: i32 = 15;
    pub const QDATETIME: i32 = 16;
    pub const QURL: i32 = 17;
    pub const QLOCALE: i32 = 18;
    pub const QRECT: i32 = 19;
    pub const QRECT_F: i32 = 20;
    pub const QSIZE: i32 = 21;
    pub const QSIZE_F: i32 = 22;
    pub const QLINE: i32 = 23;
    pub const QLINE_F: i32 = 24;
    pub const QPOINT: i32 = 25;
    pub const QPOINT_F: i32 = 26;
    pub const QVARIANT_HASH: i32 = 28;
    pub const QEASINGCURVE: i32 = 29;
    pub const QUUID: i32 = 30;
    pub const VOID_STAR: i32 = 31;
    pub const LONG: i32 = 32;
    pub const SHORT: i32 = 33;
    pub const CHAR: i32 = 34;
    pub const U_LONG: i32 = 35;
    pub const U_SHORT: i32 = 36;
    pub const U_CHAR: i32 = 37;
    pub const FLOAT: i32 = 38;
    pub const QOBJECT_STAR: i32 = 39;
    pub const SCHAR: i32 = 40;
    pub const QVARIANT: i32 = 41;
    pub const QMODELINDEX: i32 = 42;
    pub const VOID: i32 = 43;
    pub const QREGULAREXPRESSION: i32 = 44;
    pub const QJSONVALUE: i32 = 45;
    pub const QJSONOBJECT: i32 = 46;
    pub const QJSONARRAY: i32 = 47;
    pub const QJSONDOCUMENT: i32 = 48;
    pub const QBYTEARRAYLIST: i32 = 49;
    pub const QPERSISTENTMODELINDEX: i32 = 50;
    pub const NULLPTR: i32 = 51;
    pub const QCBORSIMPLETYPE: i32 = 52;
    pub const QCBORVALUE: i32 = 53;
    pub const QCBORARRAY: i32 = 54;
    pub const QCBORMAP: i32 = 55;
    pub const CHAR16: i32 = 56;
    pub const CHAR32: i32 = 57;
    pub const QVARIANTPAIR: i32 = 58;
    pub const FLOAT16: i32 = 63;
    pub const FIRST_CORE_TYPE: i32 = BOOL;
    pub const LAST_CORE_TYPE: i32 = FLOAT16;
    pub const FIRST_GUI_TYPE: i32 = 0x1000;
    pub const LAST_GUI_TYPE: i32 = 0x1017;
    pub const FIRST_WIDGETS_TYPE: i32 = 0x2000;
    pub const LAST_WIDGETS_TYPE: i32 = 0x2000;
    pub const HIGHEST_INTERNAL_ID: i32 = LAST_WIDGETS_TYPE;
    /// Starting ID for user-defined types
    pub const USER: i32 = 65536;
}

// ============================================================================
// TypeDescriptor — metadata for a registered type
// ============================================================================

/// Metadata describing a registered type.
#[derive(Debug, Clone)]
pub struct TypeDescriptor {
    /// Unique type identifier (built-in or user-assigned)
    pub type_id: i32,
    /// Canonical type name (e.g., "int", "MyClass", "QList<QString>")
    pub name: String,
    /// sizeof(T)
    pub size: usize,
    /// alignof(T)
    pub alignment: usize,
    /// Type flags (NeedsConstruction, NeedsDestruction, etc.)
    pub flags: TypeFlags,
    /// Whether this type has been registered in the global registry
    pub is_registered: bool,
}

impl TypeDescriptor {
    pub fn new(
        type_id: i32,
        name: String,
        size: usize,
        alignment: usize,
        flags: TypeFlags,
        is_registered: bool,
    ) -> Self {
        Self {
            type_id,
            name,
            size,
            alignment,
            flags,
            is_registered,
        }
    }

    /// Create a built-in descriptor with standard properties
    fn builtin(type_id: i32, name: &str, size: usize, alignment: usize, flags: TypeFlags) -> Self {
        Self::new(type_id, name.to_string(), size, alignment, flags, true)
    }
}

// ============================================================================
// Built-in type descriptors
// ============================================================================

/// Initialize all built-in type descriptors.
fn create_builtin_descriptors() -> Vec<TypeDescriptor> {
    let mut descriptors = Vec::new();

    // Primitive types with standard flags
    let int_flags = TypeFlags::RELOCATABLE_TYPE;
    let ptr_flags = TypeFlags::RELOCATABLE_TYPE | TypeFlags::IS_POINTER;

    // bool
    descriptors.push(TypeDescriptor::builtin(
        type_ids::BOOL,
        "bool",
        std::mem::size_of::<bool>(),
        std::mem::align_of::<bool>(),
        int_flags,
    ));

    // int
    descriptors.push(TypeDescriptor::builtin(
        type_ids::INT,
        "int",
        std::mem::size_of::<i32>(),
        std::mem::align_of::<i32>(),
        int_flags,
    ));

    // uint
    descriptors.push(TypeDescriptor::builtin(
        type_ids::UINT,
        "uint",
        std::mem::size_of::<u32>(),
        std::mem::align_of::<u32>(),
        int_flags,
    ));

    // long long
    descriptors.push(TypeDescriptor::builtin(
        type_ids::LONG_LONG,
        "long long",
        std::mem::size_of::<std::ffi::c_longlong>(),
        std::mem::align_of::<std::ffi::c_longlong>(),
        int_flags,
    ));

    // unsigned long long
    descriptors.push(TypeDescriptor::builtin(
        type_ids::U_LONG_LONG,
        "unsigned long long",
        std::mem::size_of::<std::ffi::c_ulonglong>(),
        std::mem::align_of::<std::ffi::c_ulonglong>(),
        int_flags,
    ));

    // double
    descriptors.push(TypeDescriptor::builtin(
        type_ids::DOUBLE,
        "double",
        std::mem::size_of::<f64>(),
        std::mem::align_of::<f64>(),
        int_flags,
    ));

    // long
    descriptors.push(TypeDescriptor::builtin(
        type_ids::LONG,
        "long",
        std::mem::size_of::<std::ffi::c_long>(),
        std::mem::align_of::<std::ffi::c_long>(),
        int_flags,
    ));

    // short
    descriptors.push(TypeDescriptor::builtin(
        type_ids::SHORT,
        "short",
        std::mem::size_of::<std::ffi::c_short>(),
        std::mem::align_of::<std::ffi::c_short>(),
        int_flags,
    ));

    // char (C++ char is one byte; Rust `char` is a Unicode scalar, so do not use it here)
    descriptors.push(TypeDescriptor::builtin(
        type_ids::CHAR,
        "char",
        1,
        1,
        int_flags,
    ));

    // unsigned long
    descriptors.push(TypeDescriptor::builtin(
        type_ids::U_LONG,
        "unsigned long",
        std::mem::size_of::<std::ffi::c_ulong>(),
        std::mem::align_of::<std::ffi::c_ulong>(),
        int_flags,
    ));

    // unsigned short
    descriptors.push(TypeDescriptor::builtin(
        type_ids::U_SHORT,
        "unsigned short",
        std::mem::size_of::<std::ffi::c_ushort>(),
        std::mem::align_of::<std::ffi::c_ushort>(),
        int_flags,
    ));

    // unsigned char
    descriptors.push(TypeDescriptor::builtin(
        type_ids::U_CHAR,
        "unsigned char",
        std::mem::size_of::<std::ffi::c_uchar>(),
        std::mem::align_of::<std::ffi::c_uchar>(),
        int_flags,
    ));

    // float
    descriptors.push(TypeDescriptor::builtin(
        type_ids::FLOAT,
        "float",
        std::mem::size_of::<f32>(),
        std::mem::align_of::<f32>(),
        int_flags,
    ));

    // void*
    descriptors.push(TypeDescriptor::builtin(
        type_ids::VOID_STAR,
        "void *",
        std::mem::size_of::<*mut c_void>(),
        std::mem::align_of::<*mut c_void>(),
        ptr_flags,
    ));

    // char16_t
    descriptors.push(TypeDescriptor::builtin(
        type_ids::CHAR16,
        "char16_t",
        std::mem::size_of::<u16>(),
        std::mem::align_of::<u16>(),
        int_flags,
    ));

    // char32_t
    descriptors.push(TypeDescriptor::builtin(
        type_ids::CHAR32,
        "char32_t",
        std::mem::size_of::<u32>(),
        std::mem::align_of::<u32>(),
        int_flags,
    ));

    // nullptr_t (pointer-sized object with all-zero representation)
    descriptors.push(TypeDescriptor::builtin(
        type_ids::NULLPTR,
        "std::nullptr_t",
        std::mem::size_of::<*mut c_void>(),
        std::mem::align_of::<*mut c_void>(),
        int_flags,
    ));

    // signed char
    descriptors.push(TypeDescriptor::builtin(
        type_ids::SCHAR,
        "signed char",
        std::mem::size_of::<std::ffi::c_schar>(),
        std::mem::align_of::<std::ffi::c_schar>(),
        int_flags,
    ));

    // QByteArray — operations are supplied by the C++ compatibility layer
    // (qRegisterMetaType<QByteArray>). Until those operations are attached,
    // the descriptor exposes non-trivial copy/destruction requirements so
    // QVariant refuses to byte-copy the C++ wrapper.
    descriptors.push(TypeDescriptor::builtin(
        type_ids::QBYTEARRAY,
        "QByteArray",
        std::mem::size_of::<QByteArray>(),
        std::mem::align_of::<QByteArray>(),
        TypeFlags::NEEDS_CONSTRUCTION
            | TypeFlags::NEEDS_DESTRUCTION
            | TypeFlags::NEEDS_COPY_CONSTRUCTION
            | TypeFlags::NEEDS_MOVE_CONSTRUCTION,
    ));

    // QString — placeholder, will be updated when QString is implemented
    // For now, use a reasonable size
    descriptors.push(TypeDescriptor::new(
        type_ids::QSTRING,
        "QString".to_string(),
        24, // placeholder: QString is typically 24 bytes (pointer + size + capacity)
        8,  // placeholder alignment
        TypeFlags::RELOCATABLE_TYPE,
        false, // not registered yet, will be registered by QString integration
    ));

    // void
    descriptors.push(TypeDescriptor::new(
        type_ids::VOID,
        "void".to_string(),
        0,
        1,
        TypeFlags::default(),
        false,
    ));

    // UnknownType
    descriptors.push(TypeDescriptor::new(
        type_ids::UNKNOWN_TYPE,
        "unknown".to_string(),
        0,
        0,
        TypeFlags::default(),
        false,
    ));

    descriptors
}

// ============================================================================
// TypeOperations — C ABI operation callbacks
// ============================================================================

/// Opaque handle to C++ type operations.
#[derive(Copy, Clone, Debug, PartialEq, Eq)]
pub struct TypeOperationsHandle {
    ptr: *const c_void,
}

// SAFETY: TypeOperationsHandle points at an immutable, process-lifetime
// `QmtTypeOperations` table (C++ `createTypeOperations<T>()` keeps it in a
// function-local static). Callbacks are copied out from the registry before
// being invoked, so no registry lock is held across the call. The C ABI
// contract requires the operations table to stay valid while the type is
// registered.
unsafe impl Send for TypeOperationsHandle {}
unsafe impl Sync for TypeOperationsHandle {}

impl TypeOperationsHandle {
    pub fn null() -> Self {
        Self {
            ptr: std::ptr::null(),
        }
    }

    pub fn new(ptr: *const c_void) -> Self {
        Self { ptr }
    }

    pub fn is_null(&self) -> bool {
        self.ptr.is_null()
    }

    pub fn as_ptr(&self) -> *const c_void {
        self.ptr
    }
}

/// C ABI mirror of the C++ `QmtTypeOperations` structure (qmt_type_ops.h).
///
/// Layout must match the C++ struct layout exactly.
#[repr(C)]
#[derive(Clone, Copy)]
pub struct QmtTypeOperations {
    pub size: u32,
    pub alignment: u16,
    pub flags: u32,
    pub default_constructor: Option<unsafe extern "C" fn(*const QmtTypeOperations, *mut c_void)>,
    pub copy_constructor:
        Option<unsafe extern "C" fn(*const QmtTypeOperations, *mut c_void, *const c_void)>,
    pub move_constructor:
        Option<unsafe extern "C" fn(*const QmtTypeOperations, *mut c_void, *mut c_void)>,
    pub destructor: Option<unsafe extern "C" fn(*const QmtTypeOperations, *mut c_void)>,
    pub compare_equality: Option<
        unsafe extern "C" fn(
            *const QmtTypeOperations,
            *const c_void,
            *const c_void,
            *mut std::os::raw::c_int,
        ),
    >,
}

// ============================================================================
// Global Type Registry
// ============================================================================

/// Central type registry owned by Rust.
///
/// The registry stores TypeDescriptors for all registered types and
/// TypeOperationsHandle for custom types with their operation callbacks.
///
/// Thread safety: concurrent reads are allowed. Writes are serialized
/// via Mutex. Locks are never held while invoking C++ callbacks.
#[derive(Debug)]
pub struct TypeRegistry {
    /// Built-in descriptors indexed by type_id
    builtins: HashMap<i32, TypeDescriptor>,
    /// Custom type descriptors (user-registered)
    custom_types: HashMap<i32, TypeDescriptor>,
    /// Custom type operations (C++ callbacks)
    custom_operations: HashMap<i32, TypeOperationsHandle>,
    /// Next user-assigned type ID counter
    next_user_id: i32,
    /// Type name -> type_id lookup cache (for fromName)
    name_to_id: HashMap<String, i32>,
}

impl TypeRegistry {
    pub fn new() -> Self {
        let mut registry = Self {
            builtins: HashMap::new(),
            custom_types: HashMap::new(),
            custom_operations: HashMap::new(),
            next_user_id: type_ids::USER,
            name_to_id: HashMap::new(),
        };

        // Register all built-in types
        for desc in create_builtin_descriptors() {
            registry.builtins.insert(desc.type_id, desc.clone());
            if desc.is_registered {
                registry.name_to_id.insert(desc.name.clone(), desc.type_id);
            }
        }

        registry
    }

    /// Look up a descriptor by its ID, including unregistered placeholders.
    ///
    /// Public queries must use [`TypeRegistry::get_registered`].
    pub fn get(&self, type_id: i32) -> Option<&TypeDescriptor> {
        // Check built-ins first, then custom
        self.builtins
            .get(&type_id)
            .or_else(|| self.custom_types.get(&type_id))
    }

    /// Look up a registered type by its ID.
    pub fn get_registered(&self, type_id: i32) -> Option<&TypeDescriptor> {
        self.get(type_id).filter(|d| d.is_registered)
    }

    /// Look up a registered type by name.
    pub fn get_by_name(&self, name: &str) -> Option<&TypeDescriptor> {
        let &type_id = self.name_to_id.get(name)?;
        self.get_registered(type_id)
    }

    /// Register a custom type with its operations.
    ///
    /// Returns the assigned type_id. For built-in types, returns the
    /// existing type_id. Returns 0 on failure.
    pub fn register_custom_type(
        &mut self,
        name: &str,
        size: usize,
        alignment: usize,
        flags: TypeFlags,
        operations: TypeOperationsHandle,
    ) -> i32 {
        if size == 0 || size > isize::MAX as usize || !alignment.is_power_of_two() {
            return 0;
        }
        if operations.is_null() || name.is_empty() {
            return 0;
        }

        // Check if already registered by name. If the type is a built-in
        // (notably QByteArray), attach the C++ operations and update metadata.
        if let Some(&existing_id) = self.name_to_id.get(name) {
            self.attach_operations(existing_id, size, alignment, operations, flags);
            return existing_id;
        }

        // A built-in descriptor may exist before its implementation is wired
        // up (for example the QString placeholder). Attaching operations
        // activates that well-known type ID instead of creating a duplicate.
        let builtin_match = self
            .builtins
            .iter()
            .find(|(_, desc)| desc.name == name)
            .map(|(&id, _)| id);
        if let Some(type_id) = builtin_match {
            self.attach_operations(type_id, size, alignment, operations, flags);
            return type_id;
        }

        // Assign new ID
        let type_id = self.next_user_id;
        self.next_user_id += 1;

        let descriptor =
            TypeDescriptor::new(type_id, name.to_string(), size, alignment, flags, true);

        self.custom_types.insert(type_id, descriptor);
        self.custom_operations.insert(type_id, operations);
        self.name_to_id.insert(name.to_string(), type_id);

        type_id
    }

    fn attach_operations(
        &mut self,
        type_id: i32,
        size: usize,
        alignment: usize,
        operations: TypeOperationsHandle,
        flags: TypeFlags,
    ) {
        self.custom_operations.insert(type_id, operations);
        let mut attached_name: Option<String> = None;
        if let Some(desc) = self.builtins.get_mut(&type_id) {
            desc.size = size;
            desc.alignment = alignment;
            desc.flags = flags;
            desc.is_registered = true;
            attached_name = Some(desc.name.clone());
        }
        if let Some(desc) = self.custom_types.get_mut(&type_id) {
            desc.size = size;
            desc.alignment = alignment;
            desc.flags = flags;
            desc.is_registered = true;
            attached_name = Some(desc.name.clone());
        }
        if let Some(name) = attached_name {
            self.name_to_id.insert(name, type_id);
        }
    }

    /// Unregister a custom type by ID.
    pub fn unregister_type(&mut self, type_id: i32) -> bool {
        if type_id <= type_ids::LAST_CORE_TYPE {
            // Cannot unregister built-in types
            return false;
        }
        if type_id < type_ids::USER {
            return false;
        }

        let name = if let Some(desc) = self.custom_types.get(&type_id) {
            desc.name.clone()
        } else {
            return false;
        };

        self.custom_types.remove(&type_id);
        self.custom_operations.remove(&type_id);
        self.name_to_id.remove(&name);

        true
    }

    /// Check if a type ID is registered.
    pub fn is_registered(&self, type_id: i32) -> bool {
        self.get(type_id).map(|d| d.is_registered).unwrap_or(false)
    }

    /// Check if a type name is registered.
    pub fn is_registered_by_name(&self, name: &str) -> bool {
        self.get_by_name(name)
            .map(|d| d.is_registered)
            .unwrap_or(false)
    }

    /// Get the next available user type ID (for FFI exposure).
    pub fn next_user_id(&self) -> i32 {
        self.next_user_id
    }

    /// Get the count of custom registered types (for FFI exposure).
    pub fn custom_type_count(&self) -> usize {
        self.custom_types.len()
    }

    /// Get operations handle for a custom type (for FFI exposure).
    pub fn get_operations(&self, type_id: i32) -> Option<TypeOperationsHandle> {
        self.custom_operations.get(&type_id).copied()
    }
}

impl Default for TypeRegistry {
    fn default() -> Self {
        Self::new()
    }
}

// ============================================================================
// Global Registry Instance
// ============================================================================

/// The global type registry.
///
/// Lazily initialized on first access via `OnceLock`, so C ABI callers do not
/// have to initialize it manually before querying built-in types.
static REGISTRY: OnceLock<Mutex<TypeRegistry>> = OnceLock::new();

/// Get a reference to the global registry, initializing it on first use.
pub(crate) fn registry() -> &'static Mutex<TypeRegistry> {
    REGISTRY.get_or_init(|| Mutex::new(TypeRegistry::new()))
}

/// Initialize the global registry (kept for C ABI compatibility).
///
/// This is a no-op if the registry is already initialized; all other entry
/// points also initialize it lazily.
pub fn init_registry() {
    let _ = registry();
}

// ============================================================================
// Safe API — internal helpers (not exposed via FFI)
// ============================================================================

/// Get type descriptor by ID.
/// Returns a clone of the descriptor, or None if not found.
pub fn get_descriptor(type_id: i32) -> Option<TypeDescriptor> {
    lock_registry().get_registered(type_id).cloned()
}

/// Get type name by ID.
pub fn get_type_name(type_id: i32) -> Option<String> {
    lock_registry()
        .get_registered(type_id)
        .map(|d| d.name.clone())
}

/// Get type size by ID.
pub fn get_type_size(type_id: i32) -> usize {
    lock_registry()
        .get_registered(type_id)
        .map(|d| d.size)
        .unwrap_or(0)
}

/// Get type alignment by ID.
pub fn get_type_alignment(type_id: i32) -> usize {
    lock_registry()
        .get_registered(type_id)
        .map(|d| d.alignment)
        .unwrap_or(0)
}

/// Get type flags by ID.
pub fn get_type_flags(type_id: i32) -> TypeFlags {
    lock_registry()
        .get_registered(type_id)
        .map(|d| d.flags)
        .unwrap_or_default()
}

/// Check if a type ID is registered.
pub fn is_type_registered(type_id: i32) -> bool {
    lock_registry().is_registered(type_id)
}

/// Get type name from name string.
pub fn find_type_by_name(name: &str) -> Option<i32> {
    lock_registry().get_by_name(name).map(|d| d.type_id)
}

// ============================================================================
// Value-management operations (shared by QMetaType FFI and QVariant)
// ============================================================================

pub(crate) fn lock_registry() -> std::sync::MutexGuard<'static, TypeRegistry> {
    registry().lock().unwrap_or_else(|e| e.into_inner())
}

fn lookup_type(type_id: i32) -> Option<(TypeDescriptor, Option<TypeOperationsHandle>)> {
    let reg = lock_registry();
    let desc = reg.get_registered(type_id)?.clone();
    let ops = reg.get_operations(type_id);
    Some((desc, ops))
}

unsafe fn ops_ref(handle: TypeOperationsHandle) -> &'static QmtTypeOperations {
    &*(handle.as_ptr() as *const QmtTypeOperations)
}

pub fn is_default_constructible(type_id: i32) -> bool {
    let Some((desc, ops)) = lookup_type(type_id) else {
        return false;
    };
    if desc.size == 0 {
        return false;
    }
    if let Some(handle) = ops {
        if unsafe { ops_ref(handle).default_constructor.is_some() } {
            return true;
        }
    }
    !desc.flags.contains(TypeFlags::NEEDS_CONSTRUCTION)
}

pub fn is_copy_constructible(type_id: i32) -> bool {
    let Some((desc, ops)) = lookup_type(type_id) else {
        return false;
    };
    if desc.size == 0 {
        return false;
    }
    if let Some(handle) = ops {
        if unsafe { ops_ref(handle).copy_constructor.is_some() } {
            return true;
        }
    }
    !desc.flags.contains(TypeFlags::NEEDS_COPY_CONSTRUCTION)
}

pub fn is_move_constructible(type_id: i32) -> bool {
    let Some((desc, ops)) = lookup_type(type_id) else {
        return false;
    };
    if desc.size == 0 {
        return false;
    }
    if let Some(handle) = ops {
        if unsafe { ops_ref(handle).move_constructor.is_some() } {
            return true;
        }
    }
    !desc.flags.contains(TypeFlags::NEEDS_MOVE_CONSTRUCTION)
}

pub fn is_destructible(type_id: i32) -> bool {
    let Some((desc, ops)) = lookup_type(type_id) else {
        return false;
    };
    if desc.size == 0 {
        return false;
    }
    if let Some(handle) = ops {
        if unsafe { ops_ref(handle).destructor.is_some() } {
            return true;
        }
    }
    !desc.flags.contains(TypeFlags::NEEDS_DESTRUCTION)
}

pub fn is_equality_comparable(type_id: i32) -> bool {
    let Some((desc, ops)) = lookup_type(type_id) else {
        return false;
    };
    if let Some(handle) = ops {
        if unsafe { ops_ref(handle).compare_equality.is_some() } {
            return true;
        }
    }
    is_builtin_scalar(type_id) && desc.size > 0
}

fn is_builtin_scalar(type_id: i32) -> bool {
    matches!(
        type_id,
        type_ids::BOOL
            | type_ids::INT
            | type_ids::UINT
            | type_ids::LONG_LONG
            | type_ids::U_LONG_LONG
            | type_ids::DOUBLE
            | type_ids::VOID_STAR
            | type_ids::LONG
            | type_ids::SHORT
            | type_ids::CHAR
            | type_ids::U_LONG
            | type_ids::U_SHORT
            | type_ids::U_CHAR
            | type_ids::FLOAT
            | type_ids::QOBJECT_STAR
            | type_ids::SCHAR
            | type_ids::NULLPTR
            | type_ids::CHAR16
            | type_ids::CHAR32
            | type_ids::FLOAT16
    )
}

/// Construct a value of `type_id` in caller-provided storage through the
/// QMetaType registry. `copy == None` default-constructs.
///
/// # Safety
/// `dst` must point to writable, suitably aligned storage of `size_of(type_id)` bytes.
pub unsafe fn construct_at(
    type_id: i32,
    dst: *mut c_void,
    copy: Option<*const c_void>,
) -> Result<(), ()> {
    if dst.is_null() {
        return Err(());
    }
    let Some((desc, ops)) = lookup_type(type_id) else {
        return Err(());
    };
    if desc.size == 0 || (dst as usize) % desc.alignment != 0 {
        return Err(());
    }

    if let Some(src) = copy {
        if !is_copy_constructible(type_id) || src.is_null() {
            return Err(());
        }
        if let Some(handle) = ops {
            let op = *ops_ref(handle);
            if let Some(cb) = op.copy_constructor {
                cb(handle.as_ptr() as *const QmtTypeOperations, dst, src);
                return Ok(());
            }
        }
        if desc.flags.contains(TypeFlags::NEEDS_COPY_CONSTRUCTION) {
            return Err(());
        }
        std::ptr::copy_nonoverlapping(src as *const u8, dst as *mut u8, desc.size);
        Ok(())
    } else {
        if !is_default_constructible(type_id) {
            return Err(());
        }
        if let Some(handle) = ops {
            let op = *ops_ref(handle);
            if let Some(cb) = op.default_constructor {
                cb(handle.as_ptr() as *const QmtTypeOperations, dst);
                return Ok(());
            }
        }
        if desc.flags.contains(TypeFlags::NEEDS_CONSTRUCTION) {
            return Err(());
        }
        std::ptr::write_bytes(dst as *mut u8, 0, desc.size);
        Ok(())
    }
}

/// Move-construct a value of `type_id` into `dst` from `src`.
///
/// The source object is left in a moved-from state and remains the caller's
/// responsibility to destroy.
///
/// # Safety
/// `dst` must point to uninitialized, suitably aligned storage and `src` must
/// point to a live value of `type_id`.
pub unsafe fn move_construct_at(
    type_id: i32,
    dst: *mut c_void,
    src: *mut c_void,
) -> Result<(), ()> {
    if dst.is_null() || src.is_null() {
        return Err(());
    }
    let Some((desc, ops)) = lookup_type(type_id) else {
        return Err(());
    };
    if desc.size == 0 || (dst as usize) % desc.alignment != 0 {
        return Err(());
    }
    if !is_move_constructible(type_id) {
        return Err(());
    }
    if let Some(handle) = ops {
        let op = *ops_ref(handle);
        if let Some(cb) = op.move_constructor {
            cb(handle.as_ptr() as *const QmtTypeOperations, dst, src);
            return Ok(());
        }
    }
    if desc.flags.contains(TypeFlags::NEEDS_MOVE_CONSTRUCTION) {
        return Err(());
    }
    std::ptr::copy_nonoverlapping(src as *const u8, dst as *mut u8, desc.size);
    Ok(())
}

/// Destroy a live value of `type_id` in place.
///
/// # Safety
/// `data` must point to a live value of `type_id`.
pub unsafe fn destruct_at(type_id: i32, data: *mut c_void) -> Result<(), ()> {
    if data.is_null() {
        return Ok(());
    }
    let Some((_desc, ops)) = lookup_type(type_id) else {
        return Ok(());
    };
    if let Some(handle) = ops {
        let op = *ops_ref(handle);
        if let Some(cb) = op.destructor {
            cb(handle.as_ptr() as *const QmtTypeOperations, data);
        }
    }
    Ok(())
}

unsafe fn compare_builtin(type_id: i32, lhs: *const c_void, rhs: *const c_void) -> Option<bool> {
    macro_rules! cmp_read {
        ($ty:ty) => {{
            let a = std::ptr::read_unaligned(lhs as *const $ty);
            let b = std::ptr::read_unaligned(rhs as *const $ty);
            Some(a == b)
        }};
    }
    match type_id {
        type_ids::BOOL => {
            let a = *(lhs as *const u8) != 0;
            let b = *(rhs as *const u8) != 0;
            Some(a == b)
        }
        type_ids::INT => cmp_read!(std::ffi::c_int),
        type_ids::UINT => cmp_read!(std::ffi::c_uint),
        type_ids::LONG_LONG => cmp_read!(std::ffi::c_longlong),
        type_ids::U_LONG_LONG => cmp_read!(std::ffi::c_ulonglong),
        type_ids::DOUBLE => cmp_read!(std::ffi::c_double),
        type_ids::FLOAT => cmp_read!(std::ffi::c_float),
        type_ids::LONG => cmp_read!(std::ffi::c_long),
        type_ids::U_LONG => cmp_read!(std::ffi::c_ulong),
        type_ids::SHORT => cmp_read!(std::ffi::c_short),
        type_ids::U_SHORT => cmp_read!(std::ffi::c_ushort),
        type_ids::CHAR => cmp_read!(std::ffi::c_char),
        type_ids::SCHAR => cmp_read!(std::ffi::c_schar),
        type_ids::U_CHAR => cmp_read!(std::ffi::c_uchar),
        type_ids::CHAR16 => cmp_read!(u16),
        type_ids::CHAR32 => cmp_read!(u32),
        type_ids::VOID_STAR | type_ids::QOBJECT_STAR | type_ids::NULLPTR => cmp_read!(usize),
        _ => None,
    }
}

/// Compare two live values of the same type using QMetaType operations.
///
/// Returns `None` if equality comparison is not supported for the type.
///
/// # Safety
/// `lhs` and `rhs` must point to live values of `type_id`.
pub unsafe fn equals_at(type_id: i32, lhs: *const c_void, rhs: *const c_void) -> Option<bool> {
    if lhs.is_null() || rhs.is_null() {
        return None;
    }
    let (desc, ops) = lookup_type(type_id)?;
    if desc.size == 0 {
        return None;
    }
    if let Some(handle) = ops {
        let op = *ops_ref(handle);
        if let Some(cb) = op.compare_equality {
            let mut result: std::os::raw::c_int = -1;
            cb(
                handle.as_ptr() as *const QmtTypeOperations,
                lhs,
                rhs,
                &mut result,
            );
            return match result {
                0 => Some(false),
                1 => Some(true),
                _ => None,
            };
        }
    }
    if desc.flags.contains(TypeFlags::IS_POINTER) {
        let a = std::ptr::read_unaligned(lhs as *const usize);
        let b = std::ptr::read_unaligned(rhs as *const usize);
        return Some(a == b);
    }
    compare_builtin(type_id, lhs, rhs)
}

// ============================================================================
// Tests
// ============================================================================

#[cfg(test)]
mod tests {
    use super::*;

    fn local_registry() -> TypeRegistry {
        TypeRegistry::new()
    }

    #[test]
    fn test_builtin_registry_contents() {
        let reg = local_registry();
        assert_eq!(reg.custom_type_count(), 0);
        assert!(!reg.is_registered(type_ids::QSTRING));
        // Placeholder descriptors still exist internally.
        assert!(reg.get(type_ids::QSTRING).is_some());
        assert!(reg.get_registered(type_ids::QSTRING).is_none());
    }

    #[test]
    fn test_builtin_type_lookup() {
        let reg = local_registry();

        let bool_desc = reg
            .get_registered(type_ids::BOOL)
            .expect("bool should be registered");
        assert_eq!(bool_desc.name, "bool");
        assert_eq!(bool_desc.size, std::mem::size_of::<bool>());
        assert_eq!(bool_desc.alignment, std::mem::align_of::<bool>());
        assert!(bool_desc.is_registered);

        let int_desc = reg
            .get_registered(type_ids::INT)
            .expect("int should be registered");
        assert_eq!(int_desc.name, "int");
        assert_eq!(int_desc.size, std::mem::size_of::<std::ffi::c_int>());
        assert_eq!(int_desc.alignment, std::mem::align_of::<std::ffi::c_int>());

        let qba_desc = reg
            .get_registered(type_ids::QBYTEARRAY)
            .expect("QByteArray should be registered");
        assert_eq!(qba_desc.name, "QByteArray");
        assert_eq!(qba_desc.size, std::mem::size_of::<QByteArray>());
    }

    #[test]
    fn test_type_lookup_by_name() {
        let reg = local_registry();
        assert!(reg.get_by_name("int").is_some());
        assert!(reg.get_by_name("bool").is_some());
        assert!(reg.get_by_name("double").is_some());
        assert!(reg.get_by_name("QByteArray").is_some());
        assert!(reg.get_by_name("QString").is_none());
        assert!(reg.get_by_name("unknown_type_xyz").is_none());
        assert!(reg.get_by_name("").is_none());
        assert_eq!(reg.get_by_name("int").unwrap().type_id, type_ids::INT);
    }

    #[test]
    fn test_unknown_type_id() {
        assert!(get_descriptor(999_999).is_none());
        assert_eq!(get_type_size(999_999), 0);
        assert_eq!(get_type_alignment(999_999), 0);
        assert_eq!(get_type_size(type_ids::QSTRING), 0);
        assert_eq!(get_type_alignment(type_ids::QSTRING), 0);
        assert_eq!(get_type_name(type_ids::QSTRING), None);
        assert_eq!(get_type_name(999_999), None);
        assert!(!is_equality_comparable(999_999));
        assert!(!is_default_constructible(999_999));
    }

    #[test]
    fn test_duplicate_registration() {
        let mut reg = local_registry();
        let ops = TypeOperationsHandle::new(0x1234 as *const c_void);

        let id1 = reg.register_custom_type("MyCustomType", 8, 8, TypeFlags::RELOCATABLE_TYPE, ops);
        assert!(id1 >= type_ids::USER);

        let id2 = reg.register_custom_type("MyCustomType", 8, 8, TypeFlags::RELOCATABLE_TYPE, ops);
        assert_eq!(id1, id2);

        // Re-registering the same name updates metadata but keeps the ID.
        let id3 =
            reg.register_custom_type("MyCustomType", 16, 16, TypeFlags::NEEDS_CONSTRUCTION, ops);
        assert_eq!(id1, id3);
        let desc = reg.get_registered(id1).unwrap();
        assert_eq!(desc.size, 16);
        assert_eq!(desc.alignment, 16);
        assert_eq!(desc.flags, TypeFlags::NEEDS_CONSTRUCTION);
    }

    #[test]
    fn test_custom_type_registration() {
        let mut reg = local_registry();
        let initial_id = reg.next_user_id();

        let ops = TypeOperationsHandle::new(0x5678 as *const c_void);

        let id = reg.register_custom_type("TestType", 16, 8, TypeFlags::RELOCATABLE_TYPE, ops);
        assert_eq!(id, initial_id);
        assert!(reg.is_registered(id));

        let desc = reg.get_registered(id).expect("custom type should be found");
        assert_eq!(desc.name, "TestType");
        assert_eq!(desc.size, 16);
        assert_eq!(desc.alignment, 8);
        assert_eq!(reg.next_user_id(), initial_id + 1);

        // Invalid registrations are rejected.
        assert_eq!(
            reg.register_custom_type("", 8, 8, TypeFlags::default(), ops),
            0
        );
        assert_eq!(
            reg.register_custom_type("Bad", 0, 8, TypeFlags::default(), ops),
            0
        );
        assert_eq!(
            reg.register_custom_type("Bad", 8, 3, TypeFlags::default(), ops),
            0
        );
        assert_eq!(
            reg.register_custom_type("Bad", 8, 0, TypeFlags::default(), ops),
            0
        );
        assert_eq!(
            reg.register_custom_type(
                "Bad",
                8,
                8,
                TypeFlags::default(),
                TypeOperationsHandle::null()
            ),
            0
        );
        assert_eq!(reg.next_user_id(), initial_id + 1);
    }

    #[test]
    fn test_builtin_attach_operations() {
        let mut reg = local_registry();
        let ops = TypeOperationsHandle::new(0x9999 as *const c_void);
        let id = reg.register_custom_type("QByteArray", 8, 8, TypeFlags::RELOCATABLE_TYPE, ops);
        assert_eq!(id, type_ids::QBYTEARRAY);
        let desc = reg.get_registered(id).unwrap();
        assert_eq!(desc.size, 8);
        assert_eq!(desc.alignment, 8);
        assert_eq!(desc.flags, TypeFlags::RELOCATABLE_TYPE);
        assert_eq!(reg.get_operations(id), Some(ops));
        assert_eq!(reg.custom_type_count(), 0);
    }

    #[test]
    fn test_placeholder_activation() {
        let mut reg = local_registry();
        let ops = TypeOperationsHandle::new(0x4444 as *const c_void);
        assert!(reg.get_by_name("QString").is_none());
        let id = reg.register_custom_type("QString", 24, 8, TypeFlags::RELOCATABLE_TYPE, ops);
        assert_eq!(id, type_ids::QSTRING);
        assert!(reg.is_registered(type_ids::QSTRING));
        assert!(reg.get_by_name("QString").is_some());
        assert_eq!(reg.get_registered(id).unwrap().size, 24);
        assert_eq!(reg.custom_type_count(), 0);
    }

    #[test]
    fn test_unregister_type() {
        let mut reg = local_registry();
        let ops = TypeOperationsHandle::new(0xABCD as *const c_void);

        let id = reg.register_custom_type("UnregisterMe", 4, 4, TypeFlags::RELOCATABLE_TYPE, ops);
        assert!(reg.is_registered(id));
        assert!(reg.unregister_type(id));
        assert!(!reg.is_registered(id));
        assert!(reg.get(id).is_none());
        assert!(reg.get_by_name("UnregisterMe").is_none());
        assert_eq!(reg.get_operations(id), None);

        assert!(!reg.unregister_type(type_ids::INT));
        assert!(!reg.unregister_type(0));
        assert!(!reg.unregister_type(type_ids::USER));
    }

    #[test]
    fn test_type_flags() {
        let reg = local_registry();

        let int_flags = reg.get_registered(type_ids::INT).unwrap().flags;
        assert_eq!(int_flags, TypeFlags::RELOCATABLE_TYPE);

        let ptr_flags = reg.get_registered(type_ids::VOID_STAR).unwrap().flags;
        assert!(ptr_flags.contains(TypeFlags::IS_POINTER));
        assert!(ptr_flags.contains(TypeFlags::RELOCATABLE_TYPE));

        let qba_flags = reg.get_registered(type_ids::QBYTEARRAY).unwrap().flags;
        assert!(qba_flags.contains(TypeFlags::NEEDS_COPY_CONSTRUCTION));
        assert!(qba_flags.contains(TypeFlags::NEEDS_DESTRUCTION));
        assert!(!qba_flags.contains(TypeFlags::RELOCATABLE_TYPE));
    }

    #[test]
    fn test_concurrent_access() {
        use std::thread;
        let handles: Vec<_> = (0..8)
            .map(|i| {
                thread::spawn(move || {
                    let type_id = (i as i32 % 6) + 1;
                    let desc = get_descriptor(type_id);
                    assert!(desc.is_some(), "Type {} should exist", type_id);
                    assert!(get_type_name(type_id).is_some());
                })
            })
            .collect();
        for h in handles {
            h.join().unwrap();
        }
    }

    #[test]
    fn test_type_size_alignment_consistency() {
        assert_eq!(get_type_size(type_ids::BOOL), std::mem::size_of::<bool>());
        assert_eq!(
            get_type_size(type_ids::INT),
            std::mem::size_of::<std::ffi::c_int>()
        );
        assert_eq!(
            get_type_size(type_ids::UINT),
            std::mem::size_of::<std::ffi::c_uint>()
        );
        assert_eq!(get_type_size(type_ids::DOUBLE), std::mem::size_of::<f64>());
        assert_eq!(get_type_size(type_ids::FLOAT), std::mem::size_of::<f32>());
        assert_eq!(
            get_type_size(type_ids::LONG_LONG),
            std::mem::size_of::<std::ffi::c_longlong>()
        );
        assert_eq!(
            get_type_size(type_ids::U_LONG_LONG),
            std::mem::size_of::<std::ffi::c_ulonglong>()
        );
        assert_eq!(get_type_size(type_ids::CHAR), 1);
        assert_eq!(get_type_alignment(type_ids::CHAR), 1);
        assert_eq!(
            get_type_size(type_ids::SHORT),
            std::mem::size_of::<std::ffi::c_short>()
        );
        assert_eq!(
            get_type_size(type_ids::U_SHORT),
            std::mem::size_of::<std::ffi::c_ushort>()
        );
        assert_eq!(
            get_type_size(type_ids::U_LONG),
            std::mem::size_of::<std::ffi::c_ulong>()
        );
        assert_eq!(
            get_type_size(type_ids::LONG),
            std::mem::size_of::<std::ffi::c_long>()
        );
        assert_eq!(get_type_size(type_ids::U_CHAR), 1);
        assert_eq!(get_type_size(type_ids::SCHAR), 1);
        assert_eq!(
            get_type_size(type_ids::VOID_STAR),
            std::mem::size_of::<*mut c_void>()
        );
        assert_eq!(
            get_type_size(type_ids::NULLPTR),
            std::mem::size_of::<*mut c_void>()
        );
        assert_eq!(get_type_size(type_ids::CHAR16), 2);
        assert_eq!(get_type_size(type_ids::CHAR32), 4);

        assert_eq!(
            get_type_alignment(type_ids::INT),
            std::mem::align_of::<std::ffi::c_int>()
        );
        assert_eq!(
            get_type_alignment(type_ids::DOUBLE),
            std::mem::align_of::<f64>()
        );
        assert_eq!(
            get_type_alignment(type_ids::VOID_STAR),
            std::mem::align_of::<*mut c_void>()
        );
    }

    #[test]
    fn test_invalid_descriptors() {
        assert_eq!(get_type_size(0), 0);
        assert_eq!(get_type_alignment(0), 0);
        assert_eq!(get_type_size(-1), 0);
        assert_eq!(get_type_alignment(-1), 0);
        assert!(get_type_flags(0).is_empty());
    }

    #[test]
    fn test_null_operations_handle() {
        let ops = TypeOperationsHandle::null();
        assert!(ops.is_null());
        let ops2 = TypeOperationsHandle::new(0x1234 as *const c_void);
        assert!(!ops2.is_null());
    }

    #[test]
    fn test_built_in_type_count() {
        let reg = local_registry();
        assert!(reg.builtins.len() > 20);
    }

    #[test]
    fn test_builtin_capabilities() {
        assert!(is_default_constructible(type_ids::INT));
        assert!(is_copy_constructible(type_ids::INT));
        assert!(is_move_constructible(type_ids::INT));
        assert!(is_destructible(type_ids::INT));
        assert!(is_equality_comparable(type_ids::INT));
        assert!(is_equality_comparable(type_ids::CHAR));
        assert!(is_default_constructible(type_ids::NULLPTR));
        assert!(!is_equality_comparable(type_ids::QBYTEARRAY));
        assert!(!is_copy_constructible(type_ids::QBYTEARRAY));
        assert!(!is_default_constructible(type_ids::QBYTEARRAY));
        assert!(!is_default_constructible(type_ids::QSTRING));
        assert!(!is_destructible(type_ids::VOID));
    }

    #[test]
    fn test_builtin_value_operations() {
        let layout = std::alloc::Layout::from_size_align(4, 4).unwrap();
        unsafe {
            let dst = std::alloc::alloc(layout) as *mut c_void;
            let dst2 = std::alloc::alloc(layout) as *mut c_void;
            let dst3 = std::alloc::alloc(layout) as *mut c_void;
            assert!(!dst.is_null() && !dst2.is_null() && !dst3.is_null());

            let mut x: i32 = 40;
            assert!(
                construct_at(type_ids::INT, dst, Some(&x as *const i32 as *const c_void)).is_ok()
            );
            assert_eq!(*(dst as *const i32), 40);
            x = 41;
            assert!(
                construct_at(type_ids::INT, dst2, Some(&x as *const i32 as *const c_void)).is_ok()
            );
            assert_eq!(*(dst2 as *const i32), 41);
            let mut y: i32 = 7;
            assert_eq!(
                equals_at(type_ids::INT, dst2, &y as *const i32 as *const c_void),
                Some(false)
            );
            y = 41;
            assert_eq!(
                equals_at(type_ids::INT, dst2, &y as *const i32 as *const c_void),
                Some(true)
            );
            assert!(move_construct_at(type_ids::INT, dst3, dst2 as *mut c_void).is_ok());
            assert_eq!(*(dst3 as *const i32), 41);
            assert!(destruct_at(type_ids::INT, dst).is_ok());
            assert!(destruct_at(type_ids::INT, dst3).is_ok());

            std::alloc::dealloc(dst as *mut u8, layout);
            std::alloc::dealloc(dst2 as *mut u8, layout);
            std::alloc::dealloc(dst3 as *mut u8, layout);
        }
    }

    #[test]
    fn test_default_construct_and_errors() {
        let layout = std::alloc::Layout::from_size_align(8, 8).unwrap();
        unsafe {
            let dst = std::alloc::alloc_zeroed(layout) as *mut c_void;
            assert!(!dst.is_null());
            // Default-construct double using zero-initialization.
            assert!(construct_at(type_ids::DOUBLE, dst, None).is_ok());
            assert_eq!(*(dst as *const f64), 0.0);
            // Misaligned destination is rejected.
            assert!(construct_at(type_ids::DOUBLE, dst.add(1), None).is_err());
            // Null source for copy is rejected.
            assert!(construct_at(type_ids::DOUBLE, dst, None).is_ok());
            assert!(construct_at(type_ids::UINT, dst, Some(std::ptr::null())).is_err());
            std::alloc::dealloc(dst as *mut u8, layout);
        }
    }

    #[test]
    fn test_builtin_comparisons() {
        unsafe {
            let a: i64 = -5;
            let b: i64 = -5;
            let c: i64 = 7;
            assert_eq!(
                equals_at(
                    type_ids::LONG_LONG,
                    &a as *const _ as *const c_void,
                    &b as *const _ as *const c_void
                ),
                Some(true)
            );
            assert_eq!(
                equals_at(
                    type_ids::LONG_LONG,
                    &a as *const _ as *const c_void,
                    &c as *const _ as *const c_void
                ),
                Some(false)
            );

            let f1: f32 = f32::NAN;
            let f2: f32 = f32::NAN;
            assert_eq!(
                equals_at(
                    type_ids::FLOAT,
                    &f1 as *const _ as *const c_void,
                    &f2 as *const _ as *const c_void
                ),
                Some(false)
            );

            let ch1: std::ffi::c_char = 65;
            let ch2: std::ffi::c_char = 65;
            assert_eq!(
                equals_at(
                    type_ids::CHAR,
                    &ch1 as *const _ as *const c_void,
                    &ch2 as *const _ as *const c_void
                ),
                Some(true)
            );

            let p1: *mut c_void = std::ptr::null_mut();
            let p2: *mut c_void = std::ptr::null_mut();
            assert_eq!(
                equals_at(
                    type_ids::VOID_STAR,
                    &p1 as *const _ as *const c_void,
                    &p2 as *const _ as *const c_void
                ),
                Some(true)
            );
            assert_eq!(
                equals_at(
                    type_ids::FLOAT16,
                    &p1 as *const _ as *const c_void,
                    &p2 as *const _ as *const c_void
                ),
                None
            );
        }
    }

    #[test]
    fn test_ops_struct_layout() {
        // On 64-bit platforms the C struct is 56 bytes:
        // 4 + 2 (+2 padding) + 4 + 5 pointers = 56.
        if std::mem::size_of::<usize>() == 8 {
            assert_eq!(std::mem::size_of::<QmtTypeOperations>(), 56);
        }
    }
}
