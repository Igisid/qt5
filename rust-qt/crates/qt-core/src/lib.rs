//! # qt-core — Qt Core Value Types (Rust Implementation)
//!
//! This crate implements Qt Core value types in Rust.
//! The public API is exposed via C ABI for use from C++.

#![feature(thread_id_value)]

pub mod qbytearray;
pub mod qbytearray_ffi;
pub mod qstring;
pub mod qstring_ffi;
pub mod qobject;
pub mod qobject_ffi;
pub mod qmetatype;
pub mod qmetatype_ffi;
pub mod qvariant;
pub mod qvariant_ffi;
pub mod qdate;
pub mod qdate_ffi;
pub mod qtime;
pub mod qtime_ffi;
pub mod qdatetime;
pub mod qdatetime_ffi;

#[cfg(test)]
mod qobject_tests;

pub use qbytearray::QByteArray;
pub use qvariant::QVariant;
pub use qstring::QString;
pub use qdate::QDate;
pub use qtime::QTime;
pub use qdatetime::QDateTime;
