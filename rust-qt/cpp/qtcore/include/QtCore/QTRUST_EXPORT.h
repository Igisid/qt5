// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// Symbol visibility policy for the QTRust Qt Core shared library.
//
// Public C++ wrapper classes and the C ABI functions referenced by inline
// headers/templates are annotated with QTRUST_EXPORT.  Internal Rust and C++
// symbols remain hidden and are additionally filtered by the linker version
// script on ELF platforms.

#ifndef QTRUST_EXPORT_H
#define QTRUST_EXPORT_H

#if defined(QTRUST_QT_CORE_STATIC)
#  define QTRUST_EXPORT
#elif defined(_WIN32) || defined(__CYGWIN__)
#  if defined(QTRUST_QT_CORE_BUILDING_LIBRARY)
#    define QTRUST_EXPORT __declspec(dllexport)
#  else
#    define QTRUST_EXPORT __declspec(dllimport)
#  endif
#elif defined(__GNUC__) || defined(__clang__)
#  define QTRUST_EXPORT __attribute__((visibility("default")))
#else
#  define QTRUST_EXPORT
#endif

// Backwards-compatible alias used by older QObject declarations.
#ifndef QTRUST_QOBJECT_EXPORT
#  define QTRUST_QOBJECT_EXPORT QTRUST_EXPORT
#endif

#endif // QTRUST_EXPORT_H
