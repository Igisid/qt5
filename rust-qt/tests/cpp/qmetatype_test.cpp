// Copyright (C) 2026 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only

#include <QtCore/QMetaType/QMetaTypeId.h>
#include <QtCore/QMetaType/QMetaType.h>
#include <QtCore/QByteArray.h>
#include <iostream>
#include <new>
#include <cstring>
#include <cassert>
#include <cerrno>

QT_BEGIN_NAMESPACE

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name) \
    do { \
        std::cout << "  Test: " #name << " ... "; \
        try { name(); std::cout << "PASSED\n"; ++tests_passed; } \
        catch (const char* msg) { std::cout << "FAILED: " << msg << "\n"; ++tests_failed; } \
        catch (...) { std::cout << "FAILED: unknown exception\n"; ++tests_failed; } \
    } while(0)

#define ASSERT(cond, msg) \
    do { if (!(cond)) throw msg; } while(0)

#define ASSERT_EQ(a, b) \
    do { if ((a) != (b)) throw "assertion failed: " #a " == " #b; } while(0)

#define ASSERT_NE(a, b) \
    do { if ((a) == (b)) throw "assertion failed: " #a " != " #b; } while(0)

#define ASSERT_GE(a, b) \
    do { if (!((a) >= (b))) throw "assertion failed: " #a " >= " #b; } while(0)
#define ASSERT_GT(a, b) \
    do { if (!((a) > (b))) throw "assertion failed: " #a " > " #b; } while(0)

#define ASSERT_TRUE(x) ASSERT((x), "assertion failed: " #x)
#define ASSERT_FALSE(x) ASSERT(!(x), "assertion failed: !" #x)

// ============================================================================
// Test types
// ============================================================================

struct TrivialType {
    int value;
    TrivialType() : value(42) {}
    TrivialType(int v) : value(v) {}
    TrivialType(const TrivialType& o) : value(o.value) {}
    TrivialType(TrivialType&& o) noexcept : value(o.value) { o.value = 0; }
    TrivialType& operator=(const TrivialType& o) { value = o.value; return *this; }
    ~TrivialType() = default;
    bool operator==(const TrivialType& o) const { return value == o.value; }
};

struct NonTrivialType {
    int* data;
    NonTrivialType() : data(new int(0)) {}
    NonTrivialType(int v) : data(new int(v)) {}
    NonTrivialType(const NonTrivialType& o) : data(new int(*o.data)) {}
    NonTrivialType(NonTrivialType&& o) noexcept : data(o.data) { o.data = nullptr; }
    ~NonTrivialType() { if (data) { delete data; data = nullptr; } }
    NonTrivialType& operator=(const NonTrivialType& o) {
        if (this != &o) { delete data; data = new int(*o.data); }
        return *this;
    }
    bool operator==(const NonTrivialType& o) const {
        return data && o.data && *data == *o.data;
    }
};

struct alignas(128) OverAlignedType {
    alignas(128) char buffer[128];
    int magic;
    OverAlignedType() : magic(42) { std::memset(buffer, 0, 128); }
    ~OverAlignedType() { magic = 0; }
    bool operator==(const OverAlignedType& o) const {
        return magic == o.magic && std::memcmp(buffer, o.buffer, 128) == 0;
    }
};

struct NonCopyableType {
    int value;
    NonCopyableType() : value(1) {}
    NonCopyableType(int v) : value(v) {}
    ~NonCopyableType() = default;
    NonCopyableType(const NonCopyableType&) = delete;
    NonCopyableType& operator=(const NonCopyableType&) = delete;
    NonCopyableType(NonCopyableType&& o) noexcept : value(o.value) { o.value = 0; }
    NonCopyableType& operator=(NonCopyableType&& o) noexcept {
        value = o.value; o.value = 0; return *this;
    }
    bool operator==(const NonCopyableType& o) const { return value == o.value; }
};

Q_DECLARE_METATYPE_CUSTOM(TrivialType)
Q_DECLARE_METATYPE_CUSTOM(NonTrivialType)
Q_DECLARE_METATYPE_CUSTOM(OverAlignedType)
// NonCopyableType — registered only in Rust tests
// (C++ template can't generate copy constructors for deleted types)

// ============================================================================
// Built-in type tests
// ============================================================================

static void test_builtin_int() {
    QMetaType mt(QMetaType::Int);
    ASSERT_TRUE(mt.isValid());
    ASSERT_TRUE(mt.isRegistered());
    ASSERT_EQ(mt.id(), QMetaType::Int);
    ASSERT_EQ(mt.sizeOf(), qsizetype(sizeof(int)));
}

static void test_builtin_bool() {
    QMetaType mt(QMetaType::Bool);
    ASSERT_TRUE(mt.isValid());
    ASSERT_EQ(mt.id(), QMetaType::Bool);
    ASSERT_EQ(mt.name(), QByteArray("bool"));
}

static void test_builtin_double() {
    QMetaType mt(QMetaType::Double);
    ASSERT_TRUE(mt.isValid());
    ASSERT_EQ(mt.id(), QMetaType::Double);
    ASSERT_EQ(mt.name(), QByteArray("double"));
}

static void test_builtin_types_count() {
    int count = 0;
    for (int tid = 1; tid <= 6; tid++) {
        QMetaType mt(tid);
        if (mt.isValid()) ++count;
    }
    ASSERT_GT(count, 5);
}

static void test_unknown_type() {
    QMetaType unknown(999999);
    ASSERT_FALSE(unknown.isValid());
}

// ============================================================================
// Registration tests
// ============================================================================

static void test_trivial_type_registration() {
    int id = qRegisterMetaType<TrivialType>("TrivialType");
    ASSERT_GT(id, 0);
    ASSERT_TRUE(QMetaType::isRegistered(id));

    QMetaType mt(id);
    ASSERT_EQ(mt.name(), QByteArray("TrivialType"));
    ASSERT_TRUE(mt.isCopyConstructible());
}

static void test_non_trivial_type_registration() {
    int id = qRegisterMetaType<NonTrivialType>("NonTrivialType");
    ASSERT_GT(id, 0);

    QMetaType mt(id);
    ASSERT_TRUE(mt.isDefaultConstructible());
    ASSERT_TRUE(mt.isDestructible());
}

static void test_over_aligned_type_registration() {
    int id = qRegisterMetaType<OverAlignedType>("OverAlignedType");
    ASSERT_GT(id, 0);

    QMetaType mt(id);
    ASSERT_GE(mt.alignOf(), 128); // At least 128
}

static void test_duplicate_registration() {
    int id1 = qRegisterMetaType<TrivialType>("TrivialType");
    int id2 = qRegisterMetaType<TrivialType>("TrivialType");
    ASSERT_EQ(id1, id2);
}

// ============================================================================
// QMetaType wrapper tests
// ============================================================================

static void test_from_type() {
    QMetaType mt = QMetaType::fromType<int>();
    ASSERT_EQ(mt.id(), QMetaType::Int);
}

static void test_qMetaTypeId() {
    ASSERT_EQ(qMetaTypeId<int>(), QMetaType::Int);
    ASSERT_EQ(qMetaTypeId<bool>(), QMetaType::Bool);
}

static void test_is_valid() {
    QMetaType default_mt;
    ASSERT_FALSE(default_mt.isValid());

    QMetaType int_mt(QMetaType::Int);
    ASSERT_TRUE(int_mt.isValid());
}

static void test_is_registered() {
    QMetaType int_mt(QMetaType::Int);
    ASSERT_TRUE(int_mt.isRegistered());

    QMetaType default_mt;
    ASSERT_FALSE(default_mt.isRegistered());
}

static void test_name() {
    QMetaType int_mt(QMetaType::Int);
    ASSERT_EQ(int_mt.name(), QByteArray("int"));

    QMetaType double_mt(QMetaType::Double);
    ASSERT_EQ(double_mt.name(), QByteArray("double"));
}

static void test_size_of() {
    QMetaType int_mt(QMetaType::Int);
    ASSERT_EQ(int_mt.sizeOf(), qsizetype(sizeof(int)));
}

static void test_align_of() {
    QMetaType int_mt(QMetaType::Int);
    ASSERT_EQ(int_mt.alignOf(), qsizetype(std::alignment_of<int>::value));
}

static void test_flags() {
    QMetaType int_mt(QMetaType::Int);
    auto flags = int_mt.flags();
    // Built-in types should not need copy construction (trivially copyable)
    ASSERT_FALSE(flags.testFlag(QMetaType::NeedsCopyConstruction));
}

// ============================================================================
// Create/destroy tests
// ============================================================================

static void test_create_default() {
    QMetaType int_mt(QMetaType::Int);
    void* ptr = int_mt.create();
    ASSERT_TRUE(ptr != nullptr);
    ASSERT_EQ(*static_cast<int*>(ptr), 0);
    int_mt.destroy(ptr);
}

static void test_create_copy() {
    QMetaType int_mt(QMetaType::Int);
    int original = 42;
    void* ptr = int_mt.create(&original);
    ASSERT_TRUE(ptr != nullptr);
    ASSERT_EQ(*static_cast<int*>(ptr), 42);
    int_mt.destroy(ptr);
}

static void test_construct() {
    QMetaType int_mt(QMetaType::Int);
    alignas(int) char storage[sizeof(int)];
    void* result = int_mt.construct(storage);
    ASSERT_EQ(result, storage);
    ASSERT_EQ(*reinterpret_cast<int*>(storage), 0);

    int src = 42;
    result = int_mt.construct(storage, &src);
    ASSERT_EQ(*reinterpret_cast<int*>(storage), 42);
}

static void test_destruct() {
    QMetaType int_mt(QMetaType::Int);
    int val = 42;
    int_mt.destruct(&val); // Should not crash
}

// ============================================================================
// Copy/equals tests
// ============================================================================

static void test_copy() {
    int src = 42;
    alignas(int) char dst_storage[sizeof(int)];
    int result = qmt_copy(QMetaType::Int, dst_storage, &src);
    ASSERT_EQ(result, 0);
    ASSERT_EQ(*reinterpret_cast<int*>(dst_storage), 42);
}

static void test_equals() {
    int a = 42, b = 42, c = 100;
    ASSERT_EQ(qmt_equals(QMetaType::Int, &a, &b), 1);
    ASSERT_EQ(qmt_equals(QMetaType::Int, &a, &c), 0);
}

// ============================================================================
// Error handling tests
// ============================================================================

static void test_invalid_type_id() {
    QMetaType invalid_mt(999999);
    ASSERT_FALSE(invalid_mt.isValid());
    ASSERT_TRUE(invalid_mt.create() == nullptr);
    ASSERT_EQ(invalid_mt.sizeOf(), qsizetype(0));
}

static void test_null_pointer_handling() {
    QMetaType int_mt(QMetaType::Int);
    int_mt.destroy(nullptr);
    int_mt.destruct(nullptr);
    ASSERT_EQ(int_mt.construct(nullptr), static_cast<void*>(nullptr));
    ASSERT_EQ(qmt_copy(QMetaType::Int, nullptr, nullptr), -1);
    ASSERT_EQ(qmt_equals(QMetaType::Int, nullptr, nullptr), -1);
}

static void test_type_name_from_name() {
    int id = qmt_from_name("int");
    ASSERT_EQ(id, QMetaType::Int);

    id = qmt_from_name("double");
    ASSERT_EQ(id, QMetaType::Double);

    id = qmt_from_name("nonexistent_type_xyz");
    ASSERT_EQ(id, 0);

    id = qmt_from_name(nullptr);
    ASSERT_EQ(id, 0);
}

static void test_size_and_align_queries() {
    ASSERT_EQ(qmt_size_of(QMetaType::Int), sizeof(int));
    ASSERT_EQ(qmt_size_of(QMetaType::Double), sizeof(double));
    ASSERT_EQ(qmt_size_of(999999), 0);

    ASSERT_EQ(qmt_align_of(QMetaType::Int), std::alignment_of<int>::value);
    ASSERT_EQ(qmt_align_of(QMetaType::Double), std::alignment_of<double>::value);
}

static void test_type_flags_queries() {
    uint flags = qmt_type_flags(QMetaType::Int);
    ASSERT_EQ(flags, static_cast<uint>(QMetaType::RelocatableType));

    ASSERT_EQ(qmt_is_default_constructible(QMetaType::Int), 1);
    ASSERT_EQ(qmt_is_copy_constructible(QMetaType::Int), 1);
    ASSERT_EQ(qmt_is_move_constructible(QMetaType::Int), 1);
    ASSERT_EQ(qmt_is_destructible(QMetaType::Int), 1);
    ASSERT_EQ(qmt_is_equality_comparable(QMetaType::Int), 1);
}

static void test_custom_type_count() {
    int initial = qmt_custom_type_count();
    int id = qmt_register_type("TestTempType", nullptr);
    // nullptr ops should fail
    ASSERT_EQ(id, 0);
}

// ============================================================================
// Main
// ============================================================================

int main(int argc, char** argv) {
    (void)argc; (void)argv;

    qmt_init_registry();

    std::cout << "QMetaType C++ Integration Tests\n";
    std::cout << "================================\n\n";

    TEST(test_builtin_int);
    TEST(test_builtin_bool);
    TEST(test_builtin_double);
    TEST(test_builtin_types_count);
    TEST(test_unknown_type);

    TEST(test_trivial_type_registration);
    TEST(test_non_trivial_type_registration);
    TEST(test_over_aligned_type_registration);
    TEST(test_duplicate_registration);

    TEST(test_from_type);
    TEST(test_qMetaTypeId);
    TEST(test_is_valid);
    TEST(test_is_registered);
    TEST(test_name);
    TEST(test_size_of);
    TEST(test_align_of);
    TEST(test_flags);

    TEST(test_create_default);
    TEST(test_create_copy);
    TEST(test_construct);
    TEST(test_destruct);

    TEST(test_copy);
    TEST(test_equals);

    TEST(test_invalid_type_id);
    TEST(test_null_pointer_handling);
    TEST(test_type_name_from_name);
    TEST(test_size_and_align_queries);
    TEST(test_type_flags_queries);
    TEST(test_custom_type_count);

    std::cout << "\n================================\n";
    std::cout << "Results: " << tests_passed << " passed, "
              << tests_failed << " failed\n";

    return tests_failed > 0 ? 1 : 0;
}

QT_END_NAMESPACE
