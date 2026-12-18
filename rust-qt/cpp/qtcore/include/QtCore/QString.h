// Copyright (c) 2024+ Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// C++ compatibility layer for QString — Rust backend.
//
// This header provides a Qt-compatible QString interface that delegates
// to the Rust implementation via C ABI.
//
// Supported API (subset of full Qt QString, matching the Rust implementation):
// - Constructors: default, from UTF-16, from UTF-8, from QChar
// - Copy/move semantics
// - size(), length(), isEmpty(), isNull()
// - constData(), utf16Data()
// - append(), clear()
// - Equality comparison (==, !=)
// - toUtf8() via QByteArray
//
// NOT supported (documented in API_COVERAGE.md):
// - QStringView, QAnyStringView integration
// - Full QChar implementation
// - All QChar-specific methods
// - arg(), section(), simplified(), trimmed(), etc.
// - QLatin1StringView, QUtf8StringView
// - Regular expression, splitting, etc.
// - Large subset of QString algorithms

#ifndef QTCORE_QSTRING_H
#define QTCORE_QSTRING_H

#include <cstddef>
#include <cstring>
#include <string>
#include <utility>
#include <QtCore/QTRUST_EXPORT.h>
#include "QByteArray.h"

// Type alias matching Qt's qsizetype
using qsizetype = std::ptrdiff_t;

// C FFI declarations (defined in Rust Qt Core library)
extern "C" {
    // Creation / destruction
    QTRUST_EXPORT void* qstr_new();
    QTRUST_EXPORT void* qstr_new_from_utf16(const unsigned short*, int);
    QTRUST_EXPORT void* qstr_new_from_utf8(const char*);
    QTRUST_EXPORT void* qstr_clone(void*);
    QTRUST_EXPORT void qstr_destroy(void*);

    // Accessors
    QTRUST_EXPORT int qstr_is_empty(void*);
    QTRUST_EXPORT int qstr_is_null(void*);
    QTRUST_EXPORT int qstr_equal(void*, void*);
    QTRUST_EXPORT qsizetype qstr_size(void*);
    QTRUST_EXPORT const unsigned short* qstr_const_data(void*);
    QTRUST_EXPORT const unsigned short* qstr_utf16_data(void*);

    // Mutators
    QTRUST_EXPORT void qstr_append(void*, void*);
    QTRUST_EXPORT void qstr_clear(void*);

    // Conversion
    QTRUST_EXPORT void* qstr_to_utf8(void*);
}

/**
 * C++ QString compatibility wrapper around Rust implementation.
 *
 * This class provides a source-compatible subset of Qt's QString API.
 * All storage and core string algorithms are implemented in Rust and
 * accessed via C ABI. The wrapper merely forwards operations to the
 * Rust backend, owning an opaque QStringHandle.
 *
 * Copy semantics follow Qt's implicit sharing (copy-on-write):
 * - Copy constructor/assignment shares the underlying data (O(1))
 * - First mutation triggers a deep copy (CoW)
 *
 * @note This is a partial implementation. See API_COVERAGE.md for details.
 */
class QTRUST_EXPORT QString {
public:
    using iterator = const unsigned short*;
    using const_iterator = const unsigned short*;
    using value_type = unsigned short;
    using size_type = qsizetype;
    using difference_type = qsizetype;
    using reference = const unsigned short&;
    using const_reference = const unsigned short&;

    // -----------------------------------------------------------------------
    // Constructors
    // -----------------------------------------------------------------------

    /**
     * Default constructor — creates a null QString.
     */
    constexpr QString() noexcept : m_handle(nullptr) {}

    /**
     * Construct from a UTF-16 code unit pointer and size.
     * If size < 0, the string is null-terminated and the length
     * is determined by finding the first NUL code unit.
     * @param unicode Pointer to UTF-16 code units. May be nullptr.
     * @param size Number of code units. Negative for null-terminated.
     */
    explicit QString(const unsigned short* unicode, qsizetype size = -1) noexcept
        : m_handle(nullptr)
    {
        if (unicode) {
            if (size < 0) {
                // Null-terminated: find length
                const unsigned short* p = unicode;
                qsizetype len = 0;
                while (p[len] != 0) {
                    ++len;
                }
                m_handle = qstr_new_from_utf16(unicode, static_cast<int>(len));
            } else {
                m_handle = qstr_new_from_utf16(unicode, static_cast<int>(size));
            }
        }
    }

    /**
     * Construct from a single QChar (u16 code unit).
     */
    explicit QString(unsigned short c) noexcept : m_handle(nullptr) {
        m_handle = qstr_new_from_utf16(&c, 1);
    }

    /**
     * Construct from UTF-8 data.
     * Valid UTF-8 is converted to UTF-16. Invalid sequences are replaced
     * with the Unicode replacement character U+FFFD.
     * @param data Pointer to UTF-8 string (null-terminated). May be nullptr.
     */
    explicit QString(const char* data) noexcept : m_handle(nullptr) {
        if (data) {
            m_handle = qstr_new_from_utf8(data);
        }
    }

    /**
     * Construct from a QByteArray (converts via UTF-8).
     */
    QString(const QByteArray& ba) noexcept : m_handle(nullptr) {
        m_handle = qstr_new_from_utf8(ba.constData());
    }

    // -----------------------------------------------------------------------
    // Copy / Move semantics
    // -----------------------------------------------------------------------

    /**
     * Copy constructor — shares underlying data with @p other (CoW).
     */
    QString(const QString& other) noexcept : m_handle(nullptr) {
        if (other.m_handle) {
            m_handle = qstr_clone(other.m_handle);
        }
    }

    /**
     * Move constructor.
     */
    QString(QString&& other) noexcept : m_handle(other.m_handle) {
        other.m_handle = nullptr;
    }

    // -----------------------------------------------------------------------
    // Destructor
    // -----------------------------------------------------------------------

    /**
     * Destructor — frees the Rust-side QString.
     */
    ~QString() {
        if (m_handle) {
            qstr_destroy(m_handle);
            m_handle = nullptr;
        }
    }

    // -----------------------------------------------------------------------
    // Assignment operators
    // -----------------------------------------------------------------------

    /**
     * Copy assignment — shares underlying data with @p other (CoW).
     */
    QString& operator=(const QString& other) noexcept {
        if (this != &other) {
            if (m_handle) {
                qstr_destroy(m_handle);
                m_handle = nullptr;
            }
            if (other.m_handle) {
                m_handle = qstr_clone(other.m_handle);
            }
        }
        return *this;
    }

    /**
     * Move assignment.
     */
    QString& operator=(QString&& other) noexcept {
        if (this != &other) {
            if (m_handle) {
                qstr_destroy(m_handle);
            }
            m_handle = other.m_handle;
            other.m_handle = nullptr;
        }
        return *this;
    }

    /**
     * Assign from a UTF-8 C string.
     */
    QString& operator=(const char* str) noexcept {
        if (m_handle) {
            qstr_destroy(m_handle);
            m_handle = nullptr;
        }
        m_handle = str ? qstr_new_from_utf8(str) : nullptr;
        return *this;
    }

    // -----------------------------------------------------------------------
    // Size / emptiness
    // -----------------------------------------------------------------------

    /**
     * Return the number of UTF-16 code units in the string.
     * Returns 0 for null arrays.
     * Supplementary characters occupy two code units each.
     */
    [[nodiscard]] constexpr qsizetype size() const noexcept {
        return m_handle ? qstr_size(m_handle) : 0;
    }

    /**
     * Return the number of UTF-16 code units (alias for size()).
     */
    [[nodiscard]] constexpr qsizetype length() const noexcept {
        return size();
    }

    /**
     * Check if empty (size() == 0).
     * Null arrays are also considered empty.
     */
    [[nodiscard]] constexpr bool isEmpty() const noexcept {
        return !m_handle || qstr_is_empty(m_handle) != 0;
    }

    /**
     * Check if null (default-constructed, no data).
     * Empty (size == 0 but not null) returns false.
     */
    [[nodiscard]] constexpr bool isNull() const noexcept {
        return !m_handle || qstr_is_null(m_handle) != 0;
    }

    // -----------------------------------------------------------------------
    // Data access
    // -----------------------------------------------------------------------

    /**
     * Get a const pointer to the UTF-16 data.
     * For non-null arrays, returns pointer to internal buffer (null-terminated).
     * For null arrays, returns nullptr.
     */
    [[nodiscard]] constexpr const unsigned short* data() const noexcept {
        return m_handle ? qstr_utf16_data(m_handle) : nullptr;
    }

    /**
     * Get a const pointer to the UTF-16 data (Qt-compatible: null-terminated).
     * @returns Pointer to data, null-terminated. For null arrays,
     *          returns pointer to a static '\0'.
     */
    [[nodiscard]] constexpr const unsigned short* constData() const noexcept {
        return m_handle ? qstr_const_data(m_handle) : nullTerminatedPtr();
    }

    /**
     * Get a const pointer to the UTF-16 data for C API compatibility.
     * The pointer is guaranteed null-terminated.
     */
    [[nodiscard]] const unsigned short* utf16Data() const noexcept {
        return constData();
    }

    /**
     * Access QChar at index i (const version).
     * Returns '\0' for out-of-bounds on non-null arrays.
     * Returns '\0' for null arrays.
     */
    [[nodiscard]] constexpr const unsigned short operator[](qsizetype i) const noexcept {
        if (!m_handle || i < 0 || static_cast<qsizetype>(i) >= static_cast<qsizetype>(size())) {
            return 0;
        }
        return constData()[i];
    }

    // -----------------------------------------------------------------------
    // Modifiers
    // -----------------------------------------------------------------------

    /**
     * Append another QString.
     * Triggers copy-on-write if this string is shared.
     */
    QString& append(const QString& other) {
        if (m_handle && other.m_handle) {
            qstr_append(m_handle, other.m_handle);
        }
        return *this;
    }

    /**
     * Append a single QChar.
     * Triggers copy-on-write if shared.
     */
    QString& append(unsigned short ch) {
        // Create a temporary QString from the QChar and append
        QString temp(ch);
        return append(temp);
    }

    /**
     * Append with += operator.
     */
    QString& operator+=(const QString& other) { return append(other); }
    QString& operator+=(unsigned short ch) { return append(ch); }

    /**
     * Clear the string (set size to 0).
     */
    void clear() {
        if (m_handle) {
            qstr_clear(m_handle);
        }
    }

    // -----------------------------------------------------------------------
    // Comparison operators
    // -----------------------------------------------------------------------

    /**
     * Equality comparison.
     */
    [[nodiscard]] friend bool operator==(const QString& a, const QString& b) noexcept {
        if (a.m_handle == b.m_handle) return true;
        if (!a.m_handle && !b.m_handle) return true;
        if (!a.m_handle || !b.m_handle) return false;
        return qstr_equal(a.m_handle, b.m_handle) != 0;
    }

    [[nodiscard]] friend bool operator!=(const QString& a, const QString& b) noexcept {
        return !(a == b);
    }

    // -----------------------------------------------------------------------
    // toUtf8 conversion
    // -----------------------------------------------------------------------

    /**
     * Convert to QByteArray (UTF-8 encoding).
     * Uses the existing QByteArray Rust implementation.
     */
    [[nodiscard]] QByteArray toUtf8() const {
        if (!m_handle) return QByteArray();
        return *reinterpret_cast<const QByteArray*>(
            qstr_to_utf8(m_handle)
        );
    }

    // -----------------------------------------------------------------------
    // STL compatibility
    // -----------------------------------------------------------------------

    [[nodiscard]] constexpr iterator begin() const noexcept { return constData(); }
    [[nodiscard]] constexpr iterator end() const noexcept { return constData() + size(); }

private:
    // Opaque handle to Rust QString
    void* m_handle;

    /** Return a static null-terminated pointer for null QByteArray constData() */
    static const unsigned short* nullTerminatedPtr() noexcept {
        static const unsigned short empty = 0;
        return &empty;
    }

    // Friend the C FFI functions
    friend void* qstr_new();
    friend void* qstr_new_from_utf16(const unsigned short*, int);
    friend void* qstr_new_from_utf8(const char*);
    friend void* qstr_clone(void*);
    friend void qstr_destroy(void*);
    friend int qstr_is_empty(void*);
    friend int qstr_is_null(void*);
    friend int qstr_equal(void*, void*);
    friend qsizetype qstr_size(void*);
    friend const unsigned short* qstr_const_data(void*);
    friend const unsigned short* qstr_utf16_data(void*);
    friend void qstr_append(void*, void*);
    friend void qstr_clear(void*);
    friend void* qstr_to_utf8(void*);
};

#endif // QTCORE_QSTRING_H
