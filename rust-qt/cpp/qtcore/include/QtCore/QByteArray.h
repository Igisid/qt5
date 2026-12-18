// Copyright (c) 2024+ Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// C++ compatibility layer for QByteArray — Rust backend.
//
// This header provides a Qt-compatible QByteArray interface that delegates
// to the Rust implementation via C ABI.
//
// Supported API (subset of full Qt QByteArray):
// - Constructors: default, from C string, from ptr+length
// - Copy/move semantics
// - size(), isEmpty(), isNull()
// - constData(), data()
// - append()
// - clear()
// - Equality comparison (==, !=)
//
// NOT supported (documented in API_COVERAGE.md):
// - Base64 encoding/decoding
// - toInt/toDouble conversions
// - split/section
// - Iterators
// - replace/insert/remove
// - toLower/toUpper/trimmed/simplified
// - And many other methods...

#ifndef QTCORE_QBYTEARRAY_H
#define QTCORE_QBYTEARRAY_H

#include <cstddef>
#include <cstring>
#include <QtCore/QTRUST_EXPORT.h>
#include <string>
#include <utility>

// C FFI declarations (defined in Rust Qt Core library)
extern "C" {
    // Creation / destruction
    QTRUST_EXPORT void* qba_new();
    QTRUST_EXPORT void* qba_new_from_cstr(const char*);
    QTRUST_EXPORT void* qba_new_from_ptr(const unsigned char*, size_t);
    QTRUST_EXPORT void* qba_clone(void*);
    QTRUST_EXPORT void qba_destroy(void*);

    // Accessors
    QTRUST_EXPORT std::ptrdiff_t qba_size(void*);
    QTRUST_EXPORT int qba_is_empty(void*);
    QTRUST_EXPORT int qba_is_null(void*);
    QTRUST_EXPORT const char* qba_const_data(void*);
    QTRUST_EXPORT unsigned char* qba_data(void*);

    // Mutators
    QTRUST_EXPORT void qba_append_byte(void*, unsigned char);
    QTRUST_EXPORT void qba_append(void*, const unsigned char*, size_t);
    QTRUST_EXPORT void qba_clear(void*);
    QTRUST_EXPORT void qba_resize(void*, std::ptrdiff_t, unsigned char);

    // Comparison
    QTRUST_EXPORT int qba_equal(void*, void*);

    // Capacity
    QTRUST_EXPORT size_t qba_capacity(void*);
    QTRUST_EXPORT void qba_reserve(void*, size_t);
}

// Type alias matching Qt's qsizetype
using qsizetype = std::ptrdiff_t;

/**
 * C++ QByteArray compatibility wrapper around Rust implementation.
 *
 * This class provides a source-compatible subset of Qt's QByteArray API.
 * All storage and algorithms are implemented in Rust and accessed via C ABI.
 *
 * Copy semantics follow Qt's implicit sharing (copy-on-write):
 * - Copy constructor/assignment shares the underlying data (O(1))
 * - First mutation triggers a deep copy
 *
 * @note This is a partial implementation. See API_COVERAGE.md for details.
 */
class QTRUST_EXPORT QByteArray {
public:
    using iterator = char*;
    using const_iterator = const char*;
    using value_type = char;
    using size_type = qsizetype;
    using difference_type = qsizetype;
    using reference = char&;
    using const_reference = const char&;

    // -----------------------------------------------------------------------
    // Constructors
    // -----------------------------------------------------------------------

    /**
     * Default constructor — creates a null QByteArray.
     */
    constexpr QByteArray() noexcept : m_handle(nullptr) {}

    /**
     * Construct from a null-terminated C string.
     * @param str The C string (null-terminated). May be nullptr (creates null).
     */
    explicit QByteArray(const char* str) noexcept : m_handle(nullptr) {
        if (str) {
            m_handle = qba_new_from_cstr(str);
        }
    }

    /**
     * Construct from pointer and explicit length.
     * @param data Pointer to bytes. May be nullptr if len == 0.
     * @param size Number of bytes. Must be >= 0.
     */
    QByteArray(const char* data, qsizetype size) noexcept : m_handle(nullptr) {
        if (data && size > 0) {
            m_handle = qba_new_from_ptr(reinterpret_cast<const unsigned char*>(data), static_cast<size_t>(size));
        }
    }

    /**
     * Copy constructor — shares underlying data with @p other.
     */
    QByteArray(const QByteArray& other) noexcept : m_handle(nullptr) {
        if (other.m_handle) {
            m_handle = qba_clone(other.m_handle);
        }
    }

    /**
     * Move constructor.
     */
    QByteArray(QByteArray&& other) noexcept : m_handle(other.m_handle) {
        other.m_handle = nullptr;
    }

    // -----------------------------------------------------------------------
    // Destructor
    // -----------------------------------------------------------------------

    /**
     * Destructor — frees the Rust-side QByteArray.
     */
    ~QByteArray() {
        if (m_handle) {
            qba_destroy(m_handle);
            m_handle = nullptr;
        }
    }

    // -----------------------------------------------------------------------
    // Assignment operators
    // -----------------------------------------------------------------------

    /**
     * Copy assignment — shares underlying data with @p other.
     */
    QByteArray& operator=(const QByteArray& other) noexcept {
        if (this != &other) {
            if (m_handle) {
                qba_destroy(m_handle);
                m_handle = nullptr;
            }
            if (other.m_handle) {
                m_handle = qba_clone(other.m_handle);
            }
        }
        return *this;
    }

    /**
     * Move assignment.
     */
    QByteArray& operator=(QByteArray&& other) noexcept {
        if (this != &other) {
            if (m_handle) {
                qba_destroy(m_handle);
            }
            m_handle = other.m_handle;
            other.m_handle = nullptr;
        }
        return *this;
    }

    /**
     * Assign from a null-terminated C string.
     */
    QByteArray& operator=(const char* str) noexcept {
        if (m_handle) {
            qba_destroy(m_handle);
        }
        m_handle = str ? qba_new_from_cstr(str) : nullptr;
        return *this;
    }

    /**
     * Swap two QByteArrays.
     */
    void swap(QByteArray& other) noexcept {
        std::swap(m_handle, other.m_handle);
    }

    // -----------------------------------------------------------------------
    // Size / emptiness
    // -----------------------------------------------------------------------

    /**
     * Return the number of bytes in the array.
     * Returns 0 for null arrays.
     */
    [[nodiscard]] constexpr qsizetype size() const noexcept {
        return m_handle ? static_cast<qsizetype>(qba_size(m_handle)) : 0;
    }

    /**
     * Return the number of bytes (alias for size()).
     */
    [[nodiscard]] constexpr qsizetype length() const noexcept {
        return size();
    }

    /**
     * Check if empty (size() == 0).
     * Null arrays are also considered empty.
     */
    [[nodiscard]] constexpr bool isEmpty() const noexcept {
        return !m_handle || qba_is_empty(m_handle) != 0;
    }

    /**
     * Check if null (default-constructed, no data).
     * Empty (size == 0 but not null) returns false.
     */
    [[nodiscard]] constexpr bool isNull() const noexcept {
        return !m_handle || qba_is_null(m_handle) != 0;
    }

    // -----------------------------------------------------------------------
    // Data access
    // -----------------------------------------------------------------------

    /**
     * Get a const pointer to the data.
     * For non-null arrays, returns pointer to internal buffer.
     * For null arrays, returns nullptr.
     */
    [[nodiscard]] constexpr const char* data() const noexcept {
        return m_handle ? qba_const_data(m_handle) : nullptr;
    }

    /**
     * Get a const pointer to the data (Qt-compatible: null-terminated).
     * @returns Pointer to data, null-terminated. For null arrays,
     *          returns pointer to a static '\0'.
     */
    [[nodiscard]] constexpr const char* constData() const noexcept {
        return m_handle ? qba_const_data(m_handle) : qt_bytearray_empty_ptr();
    }

    /**
     * Get a mutable pointer to the data.
     * @returns Non-null pointer, or nullptr if array is null.
     */
    [[nodiscard]] constexpr char* data() noexcept {
        return m_handle ? reinterpret_cast<char*>(qba_data(m_handle)) : nullptr;
    }

    /**
     * Access byte at index @p i (no bounds checking).
     * Returns '\0' for out-of-bounds on non-null arrays.
     * Returns '\0' for null arrays.
     */
    [[nodiscard]] constexpr char operator[](qsizetype i) const noexcept {
        if (!m_handle || i < 0 || static_cast<size_t>(i) >= static_cast<size_t>(size())) {
            return '\0';
        }
        return data()[i];
    }

    /**
     * Access byte at index @p i (mutable version).
     * Triggers copy-on-write if this array is shared.
     */
    [[nodiscard]] char& operator[](qsizetype i) noexcept {
        if (!m_handle || i < 0 || static_cast<size_t>(i) >= static_cast<size_t>(size())) {
            static char null_char = '\0';
            return null_char;
        }
        return data()[i];
    }

    // -----------------------------------------------------------------------
    // Modifiers
    // -----------------------------------------------------------------------

    /**
     * Append a single byte.
     * Triggers copy-on-write if shared.
     */
    QByteArray& append(char c) {
        if (m_handle) {
            qba_append_byte(m_handle, static_cast<unsigned char>(c));
        }
        return *this;
    }

    /**
     * Append from a C string.
     */
    QByteArray& append(const char* s) {
        if (!s || !m_handle) return *this;
        qba_append(m_handle, reinterpret_cast<const unsigned char*>(s), strlen(s));
        return *this;
    }

    /**
     * Append from pointer and length.
     */
    QByteArray& append(const char* s, qsizetype len) {
        if (!s || len <= 0 || !m_handle) return *this;
        qba_append(m_handle, reinterpret_cast<const unsigned char*>(s), static_cast<size_t>(len));
        return *this;
    }

    /**
     * Append another QByteArray.
     */
    QByteArray& append(const QByteArray& other) {
        if (!m_handle || !other.m_handle) return *this;
        const char* d = other.constData();
        qsizetype s = other.size();
        if (s > 0) {
            qba_append(m_handle, reinterpret_cast<const unsigned char*>(d), static_cast<size_t>(s));
        }
        return *this;
    }

    /**
     * Append with += operator.
     */
    QByteArray& operator+=(char c) { return append(c); }
    QByteArray& operator+=(const char* s) { return append(s); }
    QByteArray& operator+=(const QByteArray& a) { return append(a); }

    /**
     * Clear the array (set size to 0).
     */
    void clear() {
        if (m_handle) {
            qba_clear(m_handle);
        }
    }

    /**
     * Resize the array.
     * @param size New size. Must be >= 0.
     * @param filling Byte to fill with if growing.
     */
    void resize(qsizetype size, char filling = '\0') {
        if (m_handle) {
            qba_resize(m_handle, size, static_cast<unsigned char>(filling));
        }
    }

    // -----------------------------------------------------------------------
    // Comparison operators
    // -----------------------------------------------------------------------

    /**
     * Equality comparison.
     */
    [[nodiscard]] friend bool operator==(const QByteArray& a, const QByteArray& b) noexcept {
        if (a.m_handle == b.m_handle) return true;
        if (!a.m_handle && !b.m_handle) return true;
        if (!a.m_handle || !b.m_handle) return false;
        return qba_equal(a.m_handle, b.m_handle) != 0;
    }

    [[nodiscard]] friend bool operator!=(const QByteArray& a, const QByteArray& b) noexcept {
        return !(a == b);
    }

    [[nodiscard]] friend bool operator==(const QByteArray& a, const char* s) noexcept {
        if (!s) return a.isNull();
        QByteArray b(s);
        return a == b;
    }

    [[nodiscard]] friend bool operator==(const char* s, const QByteArray& a) noexcept {
        return a == s;
    }

    [[nodiscard]] friend bool operator!=(const QByteArray& a, const char* s) noexcept {
        return !(a == s);
    }

    [[nodiscard]] friend bool operator!=(const char* s, const QByteArray& a) noexcept {
        return !(a == s);
    }

    // -----------------------------------------------------------------------
    // STL compatibility
    // -----------------------------------------------------------------------

    [[nodiscard]] constexpr iterator begin() noexcept { return data(); }
    [[nodiscard]] constexpr const_iterator begin() const noexcept { return data(); }
    [[nodiscard]] constexpr const_iterator cbegin() const noexcept { return data(); }
    [[nodiscard]] constexpr iterator end() noexcept { return data() + size(); }
    [[nodiscard]] constexpr const_iterator end() const noexcept { return data() + size(); }
    [[nodiscard]] constexpr const_iterator cend() const noexcept { return data() + size(); }

    [[nodiscard]] constexpr size_type max_size() const noexcept {
        return static_cast<size_type>(-1);
    }

    [[nodiscard]] constexpr bool empty() const noexcept { return isEmpty(); }

    void shrink_to_fit() {} // Not implemented — no-op

    [[nodiscard]] size_t capacity() const noexcept {
        return m_handle ? static_cast<size_t>(qba_capacity(m_handle)) : 0;
    }

    void reserve(size_t new_capacity) {
        if (m_handle && new_capacity > 0) {
            qba_reserve(m_handle, new_capacity);
        }
    }

    // -----------------------------------------------------------------------
    // Conversion to std::string
    // -----------------------------------------------------------------------

    [[nodiscard]] std::string toStdString() const {
        return std::string(data(), static_cast<size_t>(size()));
    }

    [[nodiscard]] static QByteArray fromStdString(const std::string& s) {
        return QByteArray(s.data(), static_cast<qsizetype>(s.size()));
    }

private:
    // Opaque handle to Rust QByteArray
    void* m_handle;

    // Static pointer to empty char for null QByteArray constData()
    static const char* qt_bytearray_empty_ptr() noexcept {
        static const char empty = '\0';
        return &empty;
    }

    // Friend the FFI functions
    friend void* qba_new();
    friend void* qba_new_from_cstr(const char*);
    friend void* qba_new_from_ptr(const unsigned char*, size_t);
    friend void* qba_clone(void*);
    friend void qba_destroy(void*);
    friend std::ptrdiff_t qba_size(void*);
    friend int qba_is_empty(void*);
    friend int qba_is_null(void*);
    friend const char* qba_const_data(void*);
    friend unsigned char* qba_data(void*);
    friend void qba_append_byte(void*, unsigned char);
    friend void qba_append(void*, const unsigned char*, size_t);
    friend void qba_clear(void*);
    friend void qba_resize(void*, std::ptrdiff_t, unsigned char);
    friend int qba_equal(void*, void*);
    friend size_t qba_capacity(void*);
    friend void qba_reserve(void*, size_t);
};

// QByteArrayLiteral helper (matches Qt's)
#define QByteArrayLiteral(str) \
    QByteArray((str), static_cast<qsizetype>(sizeof(str) - 1))

#endif // QTCORE_QBYTEARRAY_H
