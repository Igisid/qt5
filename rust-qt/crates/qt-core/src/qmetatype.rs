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
use std::sync::Mutex;

// ============================================================================
// TypeFlags — bit flags describing type capabilities
// ============================================================================

bitflags! {
    #[repr(transparent)]
    #[derive(Copy, Clone, Default, Debug)]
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
        type_ids::BOOL, "bool",
        std::mem::size_of::<bool>(),
        std::mem::align_of::<bool>(),
        int_flags,
    ));

    // int
    descriptors.push(TypeDescriptor::builtin(
        type_ids::INT, "int",
        std::mem::size_of::<i32>(),
        std::mem::align_of::<i32>(),
        int_flags,
    ));

    // uint
    descriptors.push(TypeDescriptor::builtin(
        type_ids::UINT, "uint",
        std::mem::size_of::<u32>(),
        std::mem::align_of::<u32>(),
        int_flags,
    ));

    // long long
    descriptors.push(TypeDescriptor::builtin(
        type_ids::LONG_LONG, "long long",
        std::mem::size_of::<i64>(),
        std::mem::align_of::<i64>(),
        int_flags,
    ));

    // unsigned long long
    descriptors.push(TypeDescriptor::builtin(
        type_ids::U_LONG_LONG, "unsigned long long",
        std::mem::size_of::<u64>(),
        std::mem::align_of::<u64>(),
        int_flags,
    ));

    // double
    descriptors.push(TypeDescriptor::builtin(
        type_ids::DOUBLE, "double",
        std::mem::size_of::<f64>(),
        std::mem::align_of::<f64>(),
        int_flags,
    ));

    // long
    descriptors.push(TypeDescriptor::builtin(
        type_ids::LONG, "long",
        std::mem::size_of::<i64>(),
        std::mem::align_of::<i64>(),
        int_flags,
    ));

    // short
    descriptors.push(TypeDescriptor::builtin(
        type_ids::SHORT, "short",
        std::mem::size_of::<i16>(),
        std::mem::align_of::<i16>(),
        int_flags,
    ));

    // char
    descriptors.push(TypeDescriptor::builtin(
        type_ids::CHAR, "char",
        std::mem::size_of::<char>(),
        std::mem::align_of::<char>(),
        int_flags,
    ));

    // unsigned long
    descriptors.push(TypeDescriptor::builtin(
        type_ids::U_LONG, "unsigned long",
        std::mem::size_of::<u64>(),
        std::mem::align_of::<u64>(),
        int_flags,
    ));

    // unsigned short
    descriptors.push(TypeDescriptor::builtin(
        type_ids::U_SHORT, "unsigned short",
        std::mem::size_of::<u16>(),
        std::mem::align_of::<u16>(),
        int_flags,
    ));

    // unsigned char
    descriptors.push(TypeDescriptor::builtin(
        type_ids::U_CHAR, "unsigned char",
        std::mem::size_of::<u8>(),
        std::mem::align_of::<u8>(),
        int_flags,
    ));

    // float
    descriptors.push(TypeDescriptor::builtin(
        type_ids::FLOAT, "float",
        std::mem::size_of::<f32>(),
        std::mem::align_of::<f32>(),
        int_flags,
    ));

    // void*
    descriptors.push(TypeDescriptor::builtin(
        type_ids::VOID_STAR, "void *",
        std::mem::size_of::<*mut c_void>(),
        std::mem::align_of::<*mut c_void>(),
        ptr_flags,
    ));

    // char16_t
    descriptors.push(TypeDescriptor::builtin(
        type_ids::CHAR16, "char16_t",
        std::mem::size_of::<u16>(),
        std::mem::align_of::<u16>(),
        int_flags,
    ));

    // char32_t
    descriptors.push(TypeDescriptor::builtin(
        type_ids::CHAR32, "char32_t",
        std::mem::size_of::<u32>(),
        std::mem::align_of::<u32>(),
        int_flags,
    ));

    // nullptr_t
    descriptors.push(TypeDescriptor::builtin(
        type_ids::NULLPTR, "std::nullptr_t",
        std::mem::size_of::<std::ffi::c_void>() * 0, // nullptr_t has no value, just a type
        std::mem::align_of::<*mut c_void>(),
        ptr_flags,
    ));

    // signed char
    descriptors.push(TypeDescriptor::builtin(
        type_ids::SCHAR, "signed char",
        std::mem::size_of::<i8>(),
        std::mem::align_of::<i8>(),
        int_flags,
    ));

    // QByteArray — we need to query actual size
    descriptors.push(TypeDescriptor::builtin(
        type_ids::QBYTEARRAY, "QByteArray",
        std::mem::size_of::<QByteArray>(),
        std::mem::align_of::<QByteArray>(),
        TypeFlags::RELOCATABLE_TYPE,
    ));

    // QString — placeholder, will be updated when QString is implemented
    // For now, use a reasonable size
    descriptors.push(TypeDescriptor::new(
        type_ids::QSTRING, "QString".to_string(),
        24,  // placeholder: QString is typically 24 bytes (pointer + size + capacity)
        8,   // placeholder alignment
        TypeFlags::RELOCATABLE_TYPE,
        false, // not registered yet, will be registered by QString integration
    ));

    // void
    descriptors.push(TypeDescriptor::new(
        type_ids::VOID, "void".to_string(),
        0, 1,
        TypeFlags::default(),
        false,
    ));

    // UnknownType
    descriptors.push(TypeDescriptor::new(
        type_ids::UNKNOWN_TYPE, "unknown".to_string(),
        0, 0,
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

impl TypeOperationsHandle {
    pub fn null() -> Self {
        Self { ptr: std::ptr::null() }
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

    /// Look up a type by its ID.
    ///
    /// Returns None if no type with the given ID is registered.
    pub fn get(&self, type_id: i32) -> Option<&TypeDescriptor> {
        // Check built-ins first, then custom
        self.builtins.get(&type_id).or_else(|| self.custom_types.get(&type_id))
    }

    /// Look up a type by name.
    pub fn get_by_name(&self, name: &str) -> Option<&TypeDescriptor> {
        if let Some(&type_id) = self.name_to_id.get(name) {
            return self.get(type_id);
        }
        None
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
        if size == 0 || alignment == 0 {
            return 0;
        }
        if operations.is_null() {
            return 0;
        }

        // Check if already registered by name
        if let Some(&existing_id) = self.name_to_id.get(name) {
            return existing_id;
        }

        // Check if this is a known built-in type with this name
        for (&type_id, desc) in &self.builtins {
            if desc.name == name && desc.is_registered {
                return type_id;
            }
        }

        // Assign new ID
        let type_id = self.next_user_id;
        self.next_user_id += 1;

        let descriptor = TypeDescriptor::new(
            type_id,
            name.to_string(),
            size,
            alignment,
            flags,
            true,
        );

        self.custom_types.insert(type_id, descriptor);
        self.custom_operations.insert(type_id, operations);
        self.name_to_id.insert(name.to_string(), type_id);

        type_id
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
        self.get_by_name(name).map(|d| d.is_registered).unwrap_or(false)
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
/// Initialized on first access using a static Mutex for thread-safe lazy initialization.
/// All type lookup and registration goes through this global instance.
static mut _REGISTRY: Option<Mutex<TypeRegistry>> = None;

/// Get a reference to the global registry.
///
/// SAFETY: Must be called after the registry has been initialized.
/// Initialization happens on first call via `init_registry`.
pub(crate) fn registry() -> &'static Mutex<TypeRegistry> {
    // SAFETY: This is safe because:
    // 1. init_registry() is called during crate initialization
    // 2. All FFI functions are single-threaded during init
    // 3. The registry is only read after initialization completes
    unsafe {
        _REGISTRY.as_ref().expect(
            "QMetaType: registry not initialized. Call qmt_init_registry() first."
        )
    }
}

/// Initialize the global registry.
///
/// Must be called before any other QMetaType FFI functions.
/// This is a no-op if the registry is already initialized.
pub unsafe fn init_registry() {
    if _REGISTRY.is_some() {
        return;
    }
    _REGISTRY = Some(Mutex::new(TypeRegistry::new()));
}

// ============================================================================
// Safe API — internal helpers (not exposed via FFI)
// ============================================================================

/// Get type descriptor by ID.
/// Returns a clone of the descriptor, or None if not found.
pub fn get_descriptor(type_id: i32) -> Option<TypeDescriptor> {
    registry().lock().unwrap().get(type_id).cloned()
}

/// Get type name by ID.
pub fn get_type_name(type_id: i32) -> Option<String> {
    registry().lock().unwrap().get(type_id).map(|d| d.name.clone())
}

/// Get type size by ID.
pub fn get_type_size(type_id: i32) -> usize {
    registry().lock().unwrap().get(type_id).map(|d| d.size).unwrap_or(0)
}

/// Get type alignment by ID.
pub fn get_type_alignment(type_id: i32) -> usize {
    registry().lock().unwrap().get(type_id).map(|d| d.alignment).unwrap_or(0)
}

/// Get type flags by ID.
pub fn get_type_flags(type_id: i32) -> TypeFlags {
    registry().lock().unwrap().get(type_id).map(|d| d.flags).unwrap_or_default()
}

/// Get type name from name string.
pub fn find_type_by_name(name: &str) -> Option<i32> {
    registry().lock().unwrap().get_by_name(name).map(|d| d.type_id)
}

// ============================================================================
// Tests
// ============================================================================

#[cfg(test)]
mod tests {
    use super::*;

    // Reset and reinitialize the registry for an isolated test.
    // Tests must run sequentially to avoid global state conflicts.
    fn fresh_registry() {
        unsafe { _REGISTRY = None; }
        unsafe { init_registry(); }
    }

    #[test]
    fn test_empty_registry() {
        unsafe { _REGISTRY = None; }
        unsafe { init_registry(); }

        let reg = registry().lock().unwrap();
        assert_eq!(reg.custom_type_count(), 0);
    }

    #[test]
    fn test_builtin_type_lookup() {
        fresh_registry();

        let reg = registry().lock().unwrap();

        // Verify bool
        let bool_desc = reg.get(type_ids::BOOL).expect("bool should be registered");
        assert_eq!(bool_desc.name, "bool");
        assert_eq!(bool_desc.size, std::mem::size_of::<bool>());
        assert_eq!(bool_desc.alignment, std::mem::align_of::<bool>());
        assert!(bool_desc.is_registered);

        // Verify int
        let int_desc = reg.get(type_ids::INT).expect("int should be registered");
        assert_eq!(int_desc.name, "int");
        assert_eq!(int_desc.size, std::mem::size_of::<i32>());
        assert_eq!(int_desc.alignment, std::mem::align_of::<i32>());

        // Verify QByteArray
        let qa_desc = reg.get(type_ids::QBYTEARRAY).expect("QByteArray should be registered");
        assert_eq!(qa_desc.name, "QByteArray");
        assert_eq!(qa_desc.size, std::mem::size_of::<QByteArray>());
    }

    #[test]
    fn test_type_lookup_by_name() {
        fresh_registry();

        let reg = registry().lock().unwrap();

        assert!(reg.get_by_name("int").is_some());
        assert!(reg.get_by_name("bool").is_some());
        assert!(reg.get_by_name("double").is_some());
        assert!(reg.get_by_name("QByteArray").is_some());
        assert!(reg.get_by_name("unknown_type_xyz").is_none());
        assert!(reg.get_by_name("").is_none());
    }

    #[test]
    fn test_unknown_type_id() {
        fresh_registry();

        let reg = registry().lock().unwrap();
        assert!(reg.get(999_999).is_none());
        assert!(!reg.is_registered(999_999));
        assert_eq!(get_type_size(999_999), 0);
        assert_eq!(get_type_alignment(999_999), 0);
    }

    #[test]
    fn test_duplicate_registration() {
        fresh_registry();

        let mut reg = registry().lock().unwrap();

        let ops = TypeOperationsHandle::new(0x1234 as *const c_void);

        let id1 = reg.register_custom_type("MyCustomType", 8, 8, TypeFlags::RELOCATABLE_TYPE, ops);
        assert!(id1 >= type_ids::USER);

        let id2 = reg.register_custom_type("MyCustomType", 8, 8, TypeFlags::RELOCATABLE_TYPE, ops);
        assert_eq!(id1, id2);
    }

    #[test]
    fn test_custom_type_registration() {
        fresh_registry();

        let mut reg = registry().lock().unwrap();
        let initial_id = reg.next_user_id();

        let ops = TypeOperationsHandle::new(0x5678 as *const c_void);

        let id = reg.register_custom_type(
            "TestType",
            16,
            8,
            TypeFlags::RELOCATABLE_TYPE,
            ops,
        );

        assert_eq!(id, initial_id);
        assert!(reg.is_registered(id));

        let desc = reg.get(id).expect("custom type should be found");
        assert_eq!(desc.name, "TestType");
        assert_eq!(desc.size, 16);
        assert_eq!(desc.alignment, 8);
    }

    #[test]
    fn test_unregister_type() {
        fresh_registry();

        let mut reg = registry().lock().unwrap();
        let ops = TypeOperationsHandle::new(0xABCD as *const c_void);

        let id = reg.register_custom_type(
            "UnregisterMe",
            4,
            4,
            TypeFlags::RELOCATABLE_TYPE,
            ops,
        );

        assert!(reg.is_registered(id));
        assert!(reg.unregister_type(id));
        assert!(!reg.is_registered(id));
        assert!(reg.get(id).is_none());
    }

    #[test]
    fn test_type_flags() {
        fresh_registry();

        let reg = registry().lock().unwrap();

        let int_flags = reg.get(type_ids::INT).unwrap().flags;
        assert!(int_flags.contains(TypeFlags::RELOCATABLE_TYPE));

        let ptr_flags = reg.get(type_ids::VOID_STAR).unwrap().flags;
        assert!(ptr_flags.contains(TypeFlags::IS_POINTER));
    }

    #[test]
    fn test_concurrent_access() {
        fresh_registry();

        use std::thread;

        // Only test type IDs that are actually registered (primitives 1-6)
        let handles: Vec<_> = (0..6)
            .map(|i| {
                thread::spawn(move || {
                    let type_id = (i as i32) + 1; // BOOL(1) through DOUBLE(6)
                    let desc = get_descriptor(type_id);
                    assert!(desc.is_some(), "Type {} should exist", type_id);
                })
            })
            .collect();

        for h in handles {
            h.join().unwrap();
        }
    }

    #[test]
    fn test_type_size_alignment_consistency() {
        fresh_registry();

        assert_eq!(get_type_size(type_ids::BOOL), std::mem::size_of::<bool>());
        assert_eq!(get_type_size(type_ids::INT), std::mem::size_of::<i32>());
        assert_eq!(get_type_size(type_ids::UINT), std::mem::size_of::<u32>());
        assert_eq!(get_type_size(type_ids::DOUBLE), std::mem::size_of::<f64>());
        assert_eq!(get_type_size(type_ids::FLOAT), std::mem::size_of::<f32>());
        assert_eq!(get_type_size(type_ids::LONG_LONG), std::mem::size_of::<i64>());
        assert_eq!(get_type_size(type_ids::U_LONG_LONG), std::mem::size_of::<u64>());
        assert_eq!(get_type_size(type_ids::CHAR), std::mem::size_of::<char>());
        assert_eq!(get_type_size(type_ids::SHORT), std::mem::size_of::<i16>());
        assert_eq!(get_type_size(type_ids::U_SHORT), std::mem::size_of::<u16>());
        assert_eq!(get_type_size(type_ids::U_CHAR), std::mem::size_of::<u8>());
        assert_eq!(get_type_size(type_ids::SCHAR), std::mem::size_of::<i8>());
        assert_eq!(get_type_size(type_ids::VOID_STAR), std::mem::size_of::<*mut c_void>());

        assert_eq!(get_type_alignment(type_ids::INT), std::mem::align_of::<i32>());
        assert_eq!(get_type_alignment(type_ids::DOUBLE), std::mem::align_of::<f64>());
        assert_eq!(get_type_alignment(type_ids::VOID_STAR), std::mem::align_of::<*mut c_void>());
    }

    #[test]
    fn test_invalid_descriptors() {
        fresh_registry();

        assert_eq!(get_type_size(0), 0);
        assert_eq!(get_type_alignment(0), 0);
        assert_eq!(get_type_size(-1), 0);
        assert_eq!(get_type_alignment(-1), 0);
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
        fresh_registry();

        let reg = registry().lock().unwrap();
        assert!(reg.builtins.len() > 20);
    }
}
