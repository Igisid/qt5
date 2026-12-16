//! # qt-core — Qt Core Value Types (Rust Implementation)
//!
//! This crate implements Qt Core value types in Rust.
//! The public API is exposed via C ABI for use from C++.

#![feature(thread_id_value)]

pub mod qbytearray;
pub mod qbytearray_ffi;
pub mod qobject;
pub mod qobject_ffi;
pub mod qmetatype;
pub mod qmetatype_ffi;
pub mod qvariant;
pub mod qvariant_ffi;

#[cfg(test)]
mod qobject_tests;

pub use qbytearray::QByteArray;
pub use qvariant::QVariant;
