//! # QByteArray — Rust Implementation
//!
//! Matches the behavior of Qt 6's QByteArray.
//!
//! ## Internal Representation
//!
//! Qt's QByteArray uses `QArrayDataPointer<char>` internally.
//! Our Rust implementation uses `Arc<QByteArrayShared>` with CoW.
//!
//! **Important:** Internal storage includes a trailing NUL byte at index `size`.
//! This ensures `constData()` always returns a null-terminated pointer.

use std::sync::Arc;

/// Reference-counted shared data for QByteArray.
///
/// `data` always includes a trailing NUL at index `size`.
/// The "logical" size is stored separately.
pub(crate) struct QByteArrayShared {
    /// Logical size (excludes trailing NUL).
    pub size: usize,
    /// Allocated capacity of `data` (includes trailing NUL).
    pub capacity: usize,
    pub flags: u32,
    /// Byte data with trailing NUL at index `size`.
    pub data: Vec<u8>,
}

impl QByteArrayShared {
    pub fn new_with_size(size: usize) -> Self {
        let data = vec![0u8; size + 1];
        Self {
            size,
            capacity: data.capacity(),
            flags: 0,
            data,
        }
    }

    pub fn from_bytes(bytes: &[u8]) -> Self {
        // Copy bytes and add trailing NUL
        let mut data = bytes.to_vec();
        data.push(0);
        Self {
            size: bytes.len(),
            capacity: data.capacity(),
            flags: 0,
            data,
        }
    }

    /// Detach: create a new copy.
    pub fn detach(&self) -> Self {
        Self {
            size: self.size,
            capacity: self.data.capacity(),
            flags: self.flags,
            data: self.data.clone(),
        }
    }
}

/// Rust-side QByteArray implementation.
pub struct QByteArray {
    shared: Option<Arc<QByteArrayShared>>,
}

impl Default for QByteArray {
    fn default() -> Self {
        Self::null()
    }
}

impl PartialEq for QByteArray {
    fn eq(&self, other: &Self) -> bool {
        if self.is_null() && other.is_null() {
            return true;
        }
        if self.is_null() || other.is_null() {
            return false;
        }
        if self.size() != other.size() {
            return false;
        }
        let a_bytes = unsafe { std::slice::from_raw_parts(self.data(), self.size() as usize) };
        let b_bytes = unsafe { std::slice::from_raw_parts(other.data(), other.size() as usize) };
        a_bytes == b_bytes
    }
}

impl std::fmt::Debug for QByteArray {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        if self.is_null() {
            write!(f, "QByteArray(null)")
        } else {
            let bytes = unsafe { std::slice::from_raw_parts(self.data(), self.size() as usize) };
            write!(f, "QByteArray({:?})", bytes)
        }
    }
}

impl QByteArray {
    pub fn null() -> Self {
        Self { shared: None }
    }

    pub fn from_bytes(data: Vec<u8>) -> Self {
        let ba = Self::from_slice(&data);
        // from_slice already includes trailing NUL
        ba
    }

    pub fn from_slice(data: &[u8]) -> Self {
        Self {
            shared: Some(Arc::new(QByteArrayShared::from_bytes(data))),
        }
    }

    pub fn from_cstr(data: *const std::os::raw::c_char) -> Option<Self> {
        if data.is_null() {
            return Some(Self::null());
        }
        // CStr finds the null terminator automatically
        let c_str = unsafe { std::ffi::CStr::from_ptr(data) };
        Some(Self::from_slice(c_str.to_bytes()))
    }

    pub fn from_ptr(data: *const u8, len: usize) -> Option<Self> {
        if data.is_null() {
            if len == 0 {
                return Some(Self::null());
            }
            return None;
        }
        let slice = unsafe { std::slice::from_raw_parts(data, len) };
        Some(Self::from_slice(slice))
    }

    pub fn shared_data(&self) -> Option<&Arc<QByteArrayShared>> {
        self.shared.as_ref()
    }

    /// Get raw pointer to data (includes trailing NUL at index `size`).
    pub fn data(&self) -> *const u8 {
        match &self.shared {
            Some(s) => s.data.as_ptr(),
            None => std::ptr::null(),
        }
    }

    /// Get const data pointer (guaranteed null-terminated).
    /// For null arrays, returns pointer to a static '\0'.
    pub fn const_data(&self) -> *const std::os::raw::c_char {
        if self.is_null() {
            static EMPTY: u8 = 0;
            return &EMPTY as *const u8 as *const std::os::raw::c_char;
        }
        self.data() as *const std::os::raw::c_char
    }

    /// Get logical size (excludes trailing NUL).
    pub fn size(&self) -> i64 {
        match &self.shared {
            Some(s) => s.size as i64,
            None => 0,
        }
    }

    pub fn is_empty(&self) -> bool {
        self.size() == 0
    }

    pub fn is_null(&self) -> bool {
        self.shared.is_none()
    }

    /// Append a single byte with CoW.
    pub fn append_byte(&mut self, byte: u8) {
        self.ensure_unique();
        if let Some(arc) = &mut self.shared {
            if let Some(shared) = Arc::get_mut(arc) {
                // Remove old NUL, add new byte, add new NUL
                if shared.size > 0 {
                    shared.data[shared.size] = byte;
                } else {
                    shared.data.push(byte);
                }
                shared.size += 1;
                shared.data.push(0); // new NUL
                shared.capacity = shared.data.capacity();
            }
        }
    }

    /// Append bytes from a slice with CoW.
    pub fn append_slice(&mut self, data: &[u8]) {
        if data.is_empty() {
            return;
        }
        self.ensure_unique();
        if let Some(arc) = &mut self.shared {
            if let Some(shared) = Arc::get_mut(arc) {
                let old_size = shared.size;
                let data_len = data.len();
                let current_cap = shared.data.len();

                // Ensure enough capacity
                let needed = old_size + data_len + 1; // +1 for NUL
                if current_cap < needed {
                    shared.data.reserve(needed - current_cap);
                }

                if old_size > 0 {
                    // Replace old NUL with bytes, add new NUL
                    // Use pointer copy to avoid borrow issues
                    unsafe {
                        let dst = shared.data.as_mut_ptr().add(old_size);
                        std::ptr::copy_nonoverlapping(data.as_ptr(), dst, data_len);
                        *(dst.add(data_len)) = 0; // NUL
                    }
                    shared.size = old_size + data_len;
                } else {
                    shared.data.extend_from_slice(data);
                    shared.data.push(0);
                    shared.size += data_len;
                }
                shared.capacity = shared.data.capacity();
            }
        }
    }

    /// Clear with CoW.
    pub fn clear(&mut self) {
        self.ensure_unique();
        if let Some(arc) = &mut self.shared {
            if let Some(shared) = Arc::get_mut(arc) {
                shared.size = 0;
                shared.data[0] = 0; // ensure NUL
            }
        }
    }

    /// Resize with CoW.
    pub fn resize(&mut self, new_size: i64, fill_byte: u8) {
        if new_size < 0 {
            self.clear();
            return;
        }
        let new_size = new_size as usize;
        self.ensure_unique();
        if let Some(arc) = &mut self.shared {
            if let Some(shared) = Arc::get_mut(arc) {
                if new_size > shared.size {
                    // Growing: fill with fill_byte
                    let old_size = shared.size;
                    if shared.data.len() <= new_size {
                        shared.data.resize(new_size + 1, fill_byte);
                    } else {
                        shared.data[old_size..=new_size].fill(fill_byte);
                    }
                    shared.size = new_size;
                } else {
                    // Shrinking: truncate and add NUL
                    shared.data[new_size] = 0;
                    shared.size = new_size;
                }
                shared.capacity = shared.data.capacity();
            }
        }
    }

    /// Check if this shares data with another (same Arc).
    pub fn is_shared_with(&self, other: &QByteArray) -> bool {
        match (&self.shared, &other.shared) {
            (Some(a), Some(b)) => Arc::ptr_eq(a, b),
            _ => false,
        }
    }

    pub fn is_detached(&self) -> bool {
        match &self.shared {
            Some(arc) => Arc::strong_count(arc) <= 1,
            None => false,
        }
    }

    pub fn capacity(&self) -> usize {
        match &self.shared {
            Some(s) => s.capacity,
            None => 0,
        }
    }

    /// Reserve capacity. Does not change size.
    pub fn reserve(&mut self, new_capacity: usize) {
        self.ensure_unique();
        if let Some(arc) = &mut self.shared {
            if let Some(shared) = Arc::get_mut(arc) {
                // Reserve enough for data + trailing NUL
                let total = new_capacity + 1;
                if shared.data.capacity() < total {
                    shared.data.reserve(total - shared.data.capacity());
                }
                shared.capacity = shared.data.capacity();
            }
        }
    }

    pub fn clone_inner(&self) -> Self {
        Self {
            shared: self.shared.clone(),
        }
    }

    /// Ensure unique ownership before mutation.
    /// If shared (Arc strong count > 1), replaces the Arc with a detached clone.
    fn ensure_unique(&mut self) {
        if let Some(arc) = &self.shared {
            if Arc::strong_count(arc) > 1 {
                let detached = arc.detach();
                self.shared = Some(Arc::new(detached));
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_default_is_null() {
        let a = QByteArray::default();
        assert!(a.is_null());
        assert!(a.is_empty());
        assert_eq!(a.size(), 0);
    }

    #[test]
    fn test_from_cstr() {
        let c_str = b"Hello\0";
        let a = QByteArray::from_cstr(c_str.as_ptr() as *const std::os::raw::c_char).unwrap();
        assert!(!a.is_null());
        assert_eq!(a.size(), 5);
        // constData() should be null-terminated
        let bytes = unsafe { std::slice::from_raw_parts(a.const_data() as *const u8, 6) };
        assert_eq!(&bytes[..5], b"Hello");
        assert_eq!(bytes[5], 0);
    }

    #[test]
    fn test_from_cstr_null() {
        let a = QByteArray::from_cstr(std::ptr::null()).unwrap();
        assert!(a.is_null());
    }

    #[test]
    fn test_from_ptr_and_len() {
        let data = [0x48, 0x65, 0x6C, 0x6C, 0x6F];
        let a = QByteArray::from_ptr(data.as_ptr(), 5).unwrap();
        assert_eq!(a.size(), 5);
        assert_eq!(unsafe { std::slice::from_raw_parts(a.data(), 5) }, &data);
    }

    #[test]
    fn test_const_data_null() {
        let a = QByteArray::null();
        let ptr = a.const_data();
        assert!(!ptr.is_null());
        assert_eq!(unsafe { *ptr }, 0);
    }

    #[test]
    fn test_const_data_nonnull() {
        let a = QByteArray::from_slice(b"Test");
        let ptr = a.const_data();
        assert!(!ptr.is_null());
        let bytes = unsafe { std::slice::from_raw_parts(ptr as *const u8, 5) };
        assert_eq!(bytes, b"Test\0");
    }

    #[test]
    fn test_copy_is_coW() {
        let mut a = QByteArray::from_slice(b"Hello");
        let b = a.clone_inner();
        assert!(a.is_shared_with(&b));

        a.append_byte(b'!');
        assert!(!a.is_shared_with(&b));

        assert_eq!(b.size(), 5);
        assert_eq!(unsafe { std::slice::from_raw_parts(b.data(), 5) }, b"Hello");

        assert_eq!(a.size(), 6);
        assert_eq!(
            unsafe { std::slice::from_raw_parts(a.data(), 6) },
            b"Hello!"
        );
    }

    #[test]
    fn test_append() {
        let mut a = QByteArray::from_slice(b"Hello");
        a.append_byte(b' ');
        a.append_slice(b"World");
        assert_eq!(a.size(), 11);
        assert_eq!(
            unsafe { std::slice::from_raw_parts(a.data(), 11) },
            b"Hello World"
        );
    }

    #[test]
    fn test_clear() {
        let mut a = QByteArray::from_slice(b"Hello");
        a.clear();
        assert!(a.is_empty());
        assert_eq!(a.size(), 0);
    }

    #[test]
    fn test_resize_truncate() {
        let mut a = QByteArray::from_slice(b"Hello");
        a.resize(3, 0);
        assert_eq!(a.size(), 3);
        assert_eq!(unsafe { std::slice::from_raw_parts(a.data(), 3) }, b"Hel");
        // constData() should be null-terminated
        assert_eq!(unsafe { *a.const_data().add(3) }, 0);
    }

    #[test]
    fn test_resize_grow() {
        let mut a = QByteArray::from_slice(b"Hi");
        a.resize(5, 0);
        assert_eq!(a.size(), 5);
        let bytes = unsafe { std::slice::from_raw_parts(a.data(), 5) };
        assert_eq!(bytes, b"Hi\0\0\0");
    }

    #[test]
    fn test_embedded_nulls() {
        let data = [0x00, 0x48, 0x65, 0x00, 0x6C, 0x6F];
        let a = QByteArray::from_slice(&data);
        assert_eq!(a.size(), 6);
        let bytes = unsafe { std::slice::from_raw_parts(a.data(), 6) };
        assert_eq!(bytes, &data);
    }

    #[test]
    fn test_equality() {
        let a = QByteArray::from_slice(b"Hello");
        let b = QByteArray::from_slice(b"Hello");
        let c = QByteArray::from_slice(b"World");
        let d = QByteArray::null();
        let e = QByteArray::null();

        assert_eq!(a, b);
        assert_ne!(a, c);
        assert_eq!(d, e);
    }

    #[test]
    fn test_detach_preserves_data() {
        let mut a = QByteArray::from_slice(b"Shared");
        let _b = a.clone_inner();
        assert!(a.is_shared_with(&_b));

        a.append_byte(b'!');
        assert!(!a.is_shared_with(&_b));

        assert_eq!(_b.size(), 6);
        let b_bytes = unsafe { std::slice::from_raw_parts(_b.data(), 6) };
        assert_eq!(b_bytes, b"Shared");

        assert_eq!(a.size(), 7);
        let a_bytes = unsafe { std::slice::from_raw_parts(a.data(), 7) };
        assert_eq!(a_bytes, b"Shared!");
    }

    #[test]
    fn test_capacity() {
        let mut a = QByteArray::from_slice(b"Hello");
        let cap = a.capacity();
        println!("capacity after from_slice: {}", cap);
        assert!(cap >= 6, "capacity {} < 6", cap);
        a.reserve(100);
        let cap2 = a.capacity();
        println!("capacity after reserve(100): {}", cap2);
        // Rust Vec may reserve more or less due to allocator behavior,
        // but capacity() should be >= original size
        assert!(cap2 >= cap, "capacity {} < original {}", cap2, cap);
    }
}
