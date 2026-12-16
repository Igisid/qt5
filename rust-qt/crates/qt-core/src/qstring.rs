//! # QString — Rust UTF-16 Implementation
//! Minimal implementation with direct data ownership.

use std::fmt;

/// Rust-side QString implementation.
/// Stores UTF-16 code units with trailing NUL. Owns its data directly.
#[derive(Clone, Default)]
pub struct QString {
    data: Vec<u16>,
}

impl PartialEq for QString {
    fn eq(&self, other: &Self) -> bool {
        self.data == other.data
    }
}

impl fmt::Debug for QString {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        if self.data.len() <= 1 && self.data[0] == 0 {
            write!(f, "QString(null)")
        } else {
            // Use display_string but avoid complex borrowing
            let text = self.display_string();
            write!(f, "QString({:?})", text)
        }
    }
}

impl QString {
    /// Create a null QString (default-constructed).
    pub fn null() -> Self {
        Self { data: vec![0] }
    }

    pub fn is_null(&self) -> bool {
        self.data.len() == 1 && self.data[0] == 0
    }

    pub fn is_empty(&self) -> bool {
        self.size() == 0
    }

    pub fn size(&self) -> usize {
        if self.is_null() {
            0
        } else {
            self.data.len() - 1
        }
    }

    pub fn length(&self) -> usize {
        self.size()
    }

    pub fn data(&self) -> *const u16 {
        self.data.as_ptr()
    }

    pub fn const_data(&self) -> *const u16 {
        if self.is_null() {
            static EMPTY: u16 = 0;
            return &EMPTY as *const u16;
        }
        self.data.as_ptr()
    }

    pub fn utf16_data(&self) -> *const u16 {
        self.data.as_ptr()
    }

    fn data_slice(&self) -> &[u16] {
        let sz = self.size();
        &self.data[..sz]
    }
}

// Construction

impl QString {
    /// Create a QString from a UTF-16 code unit slice.
    pub fn from_utf16(code_units: &[u16]) -> Self {
        let mut data = code_units.to_vec();
        if data.last() != Some(&0u16) {
            data.push(0);
        }
        Self { data }
    }

    /// Create a QString from a single QChar.
    pub fn from_qchar(c: u16) -> Self {
        Self { data: vec![c, 0] }
    }

    /// Create from UTF-8 (simple ASCII).
    pub fn from_utf8(data: &[u8]) -> Self {
        let mut code_units: Vec<u16> = data.iter().map(|&b| b as u16).collect();
        code_units.push(0);
        Self { data: code_units }
    }

    /// Create from Latin-1.
    pub fn from_latin1(data: &[u8]) -> Self {
        let mut code_units: Vec<u16> = data.iter().map(|&b| b as u16).collect();
        code_units.push(0);
        Self { data: code_units }
    }
}

// Basic operations - each takes ownership and returns new state

impl QString {
    /// Clear the string.
    pub fn clear(&mut self) {
        self.data.clear();
        self.data.push(0);
    }

    /// Append another QString.
    pub fn append(&mut self, other: &Self) {
        if other.is_empty() {
            return;
        }
        if self.is_empty() {
            self.data = other.data.clone();
            return;
        }
        if other.is_null() {
            return;
        }
        let other_data = other.data_slice();
        let old_size = self.size();
        let new_size = old_size + other.size();
        if self.data.len() < new_size + 1 {
            self.data.resize(new_size + 1, 0);
        }
        self.data[old_size..old_size + other.size()].copy_from_slice(other_data);
        self.data[new_size] = 0;
    }

    /// Append a single QChar.
    pub fn append_char(&mut self, ch: u16) {
        let old_size = self.size();
        let new_size = old_size + 1;
        if self.data.len() < new_size + 1 {
            self.data.resize(new_size + 1, 0);
        }
        self.data[old_size] = ch;
        self.data[new_size] = 0;
    }

    /// Append UTF-16 code units to the end.
    pub fn append_utf16(&mut self, codes: &[u16]) {
        if codes.is_empty() {
            return;
        }
        let current_size = self.size();
        // remove trailing NUL, append, restore NUL
        if self.data.is_empty() {
            self.data.push(0);
        }
        // ensure we have trailing NUL position
        if self.data.len() == current_size + 1 {
            self.data.truncate(current_size);
        } else {
            self.data.truncate(current_size);
        }
        self.data.extend_from_slice(codes);
        self.data.push(0);
    }

    /// Insert a QChar at position.
    pub fn insert_char(&mut self, pos: usize, ch: u16) {
        if pos > self.size() {
            return;
        }
        let new_size = self.size() + 1;
        if self.data.len() < new_size + 1 {
            self.data.resize(new_size + 1, 0);
        }
        // Read source data first to avoid borrow checker issues
        let src = self.data[pos..self.size()].to_vec();
        if pos < self.size() {
            self.data[pos + 1..new_size].copy_from_slice(&src);
        }
        self.data[pos] = ch;
        self.data[new_size] = 0;
    }

    /// Remove a range of code units.
    pub fn remove_range(&mut self, start: usize, len: usize) {
        let current_size = self.size();
        if start >= current_size {
            return;
        }
        let end = start.saturating_add(len);
        let actual_len = end.saturating_sub(start);
        let new_size = current_size - actual_len;
        if new_size == 0 {
            self.data.clear();
            self.data.push(0);
            return;
        }
        // Read source data first to avoid borrow checker issues
        let remaining = current_size - end;
        if remaining > 0 && start < self.data.len() {
            let src = self.data[end..end + remaining].to_vec();
            self.data[start..start + remaining].copy_from_slice(&src);
        }
        if self.data.len() > new_size + 1 {
            self.data.truncate(new_size + 1);
        }
    }
}

// Display

impl QString {
    fn display_string(&self) -> String {
        let mut result = String::new();
        let data = self.data_slice();
        let mut i = 0;
        while i < data.len() {
            let cu = data[i];
            if (0xD800..=0xDBFF).contains(&cu) && i + 1 < data.len() {
                let low = data[i + 1];
                if (0xDC00..=0xDFFF).contains(&low) {
                    let cp: u32 =
                        0x10000 + (((cu as u32) - 0xD800) << 10) + ((low as u32) - 0xDC00);
                    if let Some(ch) = char::from_u32(cp) {
                        result.push(ch);
                    } else {
                        result.push('\u{FFFD}');
                    }
                    i += 2;
                    continue;
                }
            }
            result.push(char::from_u32(cu as u32).unwrap_or('\u{FFFD}'));
            i += 1;
        }
        result
    }
}

// Encoding conversion

impl QString {
    pub fn to_utf8(&self) -> Vec<u8> {
        let mut bytes: Vec<u8> = Vec::new();
        let data = self.data_slice();
        let mut i = 0;
        while i < data.len() {
            let cu = data[i];
            if cu <= 0x7F {
                bytes.push(cu as u8);
            } else if cu <= 0x7FF {
                bytes.push((0xC0 | ((cu >> 6) & 0x1F)) as u8);
                bytes.push((0x80 | (cu & 0x3F)) as u8);
            } else if (0xD800..=0xDBFF).contains(&cu) {
                if i + 1 < data.len() {
                    let low = data[i + 1];
                    if (0xDC00..=0xDFFF).contains(&low) {
                        let cp: u32 =
                            0x10000 + (((cu as u32) - 0xD800) << 10) + ((low as u32) - 0xDC00);
                        bytes.push((0xF0 | ((cp >> 18) & 0x07)) as u8);
                        bytes.push((0x80 | ((cp >> 12) & 0x3F)) as u8);
                        bytes.push((0x80 | ((cp >> 6) & 0x3F)) as u8);
                        bytes.push((0x80 | (cp & 0x3F)) as u8);
                        i += 2;
                        continue;
                    }
                }
                // invalid surrogate
                bytes.push(0xEF);
                bytes.push(0xBF);
                bytes.push(0xBD);
            } else if (0xDC00..=0xDFFF).contains(&cu) {
                bytes.push(0xEF);
                bytes.push(0xBF);
                bytes.push(0xBD);
            } else {
                bytes.push((0xE0 | ((cu >> 12) & 0x0F)) as u8);
                bytes.push((0x80 | ((cu >> 6) & 0x3F)) as u8);
                bytes.push((0x80 | (cu & 0x3F)) as u8);
            }
            i += 1;
        }
        bytes
    }
}

// Capacity and resize

impl QString {
    pub fn capacity(&self) -> usize {
        self.data.len()
    }

    pub fn reserve(&mut self, new_capacity: usize) {
        let needed = new_capacity + 1;
        if self.data.len() < needed {
            let mut new_data = vec![0u16; needed];
            let copy_len = self.size().min(new_data.len() - 1);
            new_data[..copy_len].copy_from_slice(&self.data[..copy_len]);
            new_data[needed - 1] = 0;
            self.data = new_data;
        }
    }

    pub fn resize(&mut self, new_size: usize) {
        self.data.resize(new_size + 1, 0);
    }

    pub fn resize_with_char(&mut self, new_size: usize, fill_char: u16) {
        self.data.resize(new_size + 1, fill_char);
        if self.data.len() > new_size {
            self.data[new_size] = 0;
        }
    }

    pub fn resize_for_overwrite(&mut self, new_size: usize) {
        self.data.resize(new_size + 1, 0);
    }
}

// Prepend char

impl QString {
    pub fn prepend_char(&mut self, ch: u16) {
        let new_size = self.size() + 1;
        if self.data.len() < new_size + 1 {
            self.data.resize(new_size + 1, 0);
        }
        let current_size = self.size();
        // Shift right
        for i in (0..current_size).rev() {
            self.data[i + 1] = self.data[i];
        }
        self.data[0] = ch;
        self.data[new_size] = 0;
    }
}

// Tests

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_null_is_null() {
        let s = QString::null();
        assert!(s.is_null());
        assert!(s.is_empty());
    }

    #[test]
    fn test_from_utf16_ascii() {
        let s = QString::from_utf16(&[0x0048, 0x0065, 0x006c, 0x006c, 0x006f]);
        assert_eq!(s.size(), 5);
    }

    #[test]
    fn test_clear() {
        let mut s = QString::from_utf16(&[0x0048, 0x0065, 0x006c, 0x006c, 0x006f]);
        s.clear();
        assert!(s.is_empty());
    }

    #[test]
    fn test_append() {
        let mut s1 = QString::from_utf16(&[0x0048, 0x0065, 0x006c]);
        let s2 = QString::from_utf16(&[0x006f, 0x0077, 0x006d]);
        s1.append(&s2);
        assert_eq!(s1.size(), 6);
    }

    #[test]
    fn test_eq_ne() {
        let s1 = QString::from_utf16(&[0x0048, 0x0065, 0x006c, 0x006c, 0x006f]);
        let s2 = QString::from_utf16(&[0x0048, 0x0065, 0x006c, 0x006c, 0x006f]);
        let s3 = QString::from_utf16(&[0x0050, 0x0072, 0x006f]);
        assert!(s1 == s2);
        assert!(s1 != s3);
    }

    #[test]
    fn test_debug() {
        let s = QString::from_utf16(&[0x0048, 0x0065, 0x006c, 0x006c, 0x006f]);
        let debug_str = format!("{:?}", s);
        assert!(debug_str.contains("Hello"));
    }

    #[test]
    fn test_surrogate_pairs() {
        let s = QString::from_utf16(&[0xD83D, 0xDE00]);
        assert_eq!(s.size(), 2);
    }

    #[test]
    fn test_embedded_null() {
        let s = QString::from_utf16(&[0x0061, 0x0000, 0x0062]);
        assert_eq!(s.size(), 3);
    }

    #[test]
    fn test_latin1() {
        let s = QString::from_latin1(b"Hello");
        assert_eq!(s.size(), 5);
    }

    #[test]
    fn test_to_utf8() {
        let s = QString::from_utf16(&[0x0048, 0x0065, 0x006c, 0x006c, 0x006f]);
        let bytes = s.to_utf8();
        assert_eq!(&bytes, b"Hello");
    }

    #[test]
    fn test_capacity() {
        let s = QString::from_utf16(&[0x0048]);
        assert!(s.capacity() >= 1);
    }

    #[test]
    fn test_resize() {
        let mut s = QString::from_utf16(&[0x0048, 0x0065]);
        s.resize(5);
        assert_eq!(s.size(), 5);
    }

    #[test]
    fn test_resize_with_char() {
        let mut s = QString::from_utf16(&[0x0048]);
        s.resize_with_char(3, 0x002A);
        assert_eq!(s.size(), 3);
    }

    #[test]
    fn test_resize_for_overwrite() {
        let mut s = QString::from_utf16(&[0x0048]);
        s.resize_for_overwrite(5);
        assert_eq!(s.size(), 5);
    }

    #[test]
    fn test_prepend_char() {
        let mut s = QString::from_utf16(&[0x006c, 0x006f]);
        s.prepend_char(0x0048);
        assert_eq!(s.size(), 3);
    }
}
