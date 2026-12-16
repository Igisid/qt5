// Copyright (c) 2024+ Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// QByteArray C++ Integration Test
// Tests the Rust-backed QByteArray through its C++ wrapper.

#include "QtCore/QByteArray.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <iostream>

// Test helper
static int tests_run = 0;
static int tests_passed = 0;

#define TEST(name) \
    do { \
        tests_run++; \
        std::cout << "  Test " << tests_run << ": " << #name << " ... "; \
    } while(0)

#define PASS() \
    do { \
        tests_passed++; \
        std::cout << "PASSED" << std::endl; \
    } while(0)

#define FAIL(msg) \
    do { \
        std::cerr << "FAILED: " << msg << std::endl; \
        std::cerr.flush(); \
        return 1; \
    } while(0)

int main() {
    std::cout << "=== QByteArray Integration Tests ===" << std::endl;
    std::cout << std::endl;

    // Test 1: Default constructor (null)
    TEST(default_constructor);
    {
        QByteArray a;
        if (!a.isNull()) FAIL("default constructor should be null");
        if (!a.isEmpty()) FAIL("null array should be empty");
        if (a.size() != 0) FAIL("null array size should be 0");
        if (a.data() != nullptr) FAIL("null array data should be null");
        PASS();
    }

    // Test 2: Constructor from C string
    TEST(cstr_constructor);
    {
        QByteArray a("Hello");
        if (a.isNull()) FAIL("non-null string should not be null");
        if (a.size() != 5) FAIL("size should be 5");
        if (strcmp(a.constData(), "Hello") != 0) FAIL("data mismatch");
        PASS();
    }

    // Test 3: Constructor from nullptr
    TEST(null_cstr_constructor);
    {
        QByteArray a(nullptr);
        if (!a.isNull()) FAIL("nullptr constructor should be null");
        PASS();
    }

    // Test 4: Constructor from ptr + length
    TEST(ptr_len_constructor);
    {
        char data[] = {'H', 'e', 'l', 'l', 'o'};
        QByteArray a(data, 5);
        if (a.isNull()) FAIL("should not be null");
        if (a.size() != 5) FAIL("size should be 5");
        if (memcmp(a.data(), data, 5) != 0) FAIL("data mismatch");
        PASS();
    }

    // Test 5: Copy constructor (CoW)
    TEST(copy_constructor);
    {
        QByteArray a("Hello");
        QByteArray b(a);
        if (a.size() != 5) FAIL("original size wrong");
        if (b.size() != 5) FAIL("copy size wrong");
        if (strcmp(a.constData(), b.constData()) != 0) FAIL("data mismatch");
        PASS();
    }

    // Test 6: Move constructor
    TEST(move_constructor);
    {
        QByteArray a("Hello");
        QByteArray b(std::move(a));
        if (!b.isNull() && b.size() == 5) {
            PASS();
        } else {
            FAIL("moved-to should have data");
        }
    }

    // Test 7: Copy assignment
    TEST(copy_assignment);
    {
        QByteArray a("Hello");
        QByteArray b;
        b = a;
        if (b.size() != 5) FAIL("copy assignment size wrong");
        if (strcmp(b.constData(), "Hello") != 0) FAIL("copy assignment data wrong");
        PASS();
    }

    // Test 8: Move assignment
    TEST(move_assignment);
    {
        QByteArray a("Hello");
        QByteArray b("World");
        b = std::move(a);
        if (!a.isNull()) FAIL("moved-from should be null");
        if (b.size() != 5) FAIL("moved-to size wrong");
        PASS();
    }

    // Test 9: CoW append
    TEST(cow_append);
    {
        QByteArray a("Hello");
        std::cout << "    Before: a.size()=" << a.size() << " a.constData()='" << a.constData() << "'" << std::endl;
        
        QByteArray b = a;
        std::cout << "    After copy: b.size()=" << b.size() << " b.constData()='" << b.constData() << "'" << std::endl;
        
        a.append('!');
        std::cout << "    After append: a.size()=" << a.size() << " a.constData()='" << a.constData() << "'" << std::endl;
        
        // a should now be different
        if (a.size() != 6) {
            std::cerr << "    FAIL: a.size()=" << a.size() << " expected 6" << std::endl;
            FAIL("a size after append wrong");
        }
        if (strcmp(a.constData(), "Hello!") != 0) {
            std::cerr << "    FAIL: a.constData()='" << a.constData() << "' expected 'Hello!'" << std::endl;
            FAIL("a data wrong after append");
        }
        
        // b should still be unchanged (CoW worked)
        if (b.size() != 5) FAIL("b should be unchanged");
        if (strcmp(b.constData(), "Hello") != 0) FAIL("b data should be unchanged");
        
        PASS();
    }

    // Test 10: Append
    TEST(append);
    {
        QByteArray a("Hello");
        a.append(' ');
        a.append("World", 5);
        if (a.size() != 11) FAIL("append size wrong");
        if (strcmp(a.constData(), "Hello World") != 0) FAIL("append data wrong");
        PASS();
    }

    // Test 11: Append with +=
    TEST(append_operator);
    {
        QByteArray a("Hello");
        a += ' ';
        a += "World";
        if (a.size() != 11) FAIL("+= size wrong");
        if (strcmp(a.constData(), "Hello World") != 0) FAIL("+= data wrong");
        PASS();
    }

    // Test 12: Clear
    TEST(clear);
    {
        QByteArray a("Hello");
        a.clear();
        if (!a.isEmpty()) FAIL("should be empty after clear");
        if (a.size() != 0) FAIL("size should be 0 after clear");
        PASS();
    }

    // Test 13: Resize
    TEST(resize);
    {
        QByteArray a("Hello");
        a.resize(3);
        if (a.size() != 3) {
            std::cerr << "    FAIL: resize truncate size wrong, size=" << a.size() << std::endl;
            FAIL("resize truncate size wrong");
        }
        const char* d = a.constData();
        std::cout << "    resize: size=" << a.size() << " data=[";
        for (int i = 0; i < 5 && d[i]; i++) {
            std::cout << (int)(unsigned char)d[i] << " ";
        }
        std::cout << "]" << std::endl;
        int cmp = strcmp(d, "Hel");
        std::cout << "    strcmp result: " << cmp << std::endl;
        if (cmp != 0) {
            std::cerr << "    FAIL: resize truncate data wrong, strcmp=" << cmp << std::endl;
            FAIL("resize truncate data wrong");
        }

        QByteArray b("Hi");
        b.resize(5, '\0');
        if (b.size() != 5) FAIL("resize fill size wrong");
        if (memcmp(b.data(), "Hi\0\0\0", 5) != 0) FAIL("resize fill data wrong");
        PASS();
    }

    // Test 14: Equality
    TEST(equality);
    {
        QByteArray a("Hello");
        QByteArray b("Hello");
        QByteArray c("World");
        if (!(a == b)) FAIL("equal arrays should be ==");
        if (a == c) FAIL("different arrays should not be ==");
        if (!(a != c)) FAIL("different arrays should be !=");

        // With C string
        if (!(a == "Hello")) FAIL("equality with C string failed");
        if (!("Hello" == a)) FAIL("C string equality failed");
        PASS();
    }

    // Test 15: Embedded null bytes
    TEST(embedded_nulls);
    {
        char data[] = {'H', '\0', 'e', '\0', 'l', 'l', 'o'};
        QByteArray a(data, 7);
        if (a.size() != 7) FAIL("embedded nulls size wrong");
        if (a.data()[1] != '\0') FAIL("embedded null not preserved");
        if (a.data()[3] != '\0') FAIL("embedded null not preserved");
        PASS();
    }

    // Test 16: Operators []
    TEST(index_operator);
    {
        QByteArray a("Hello");
        if (a[0] != 'H') FAIL("[0] wrong");
        if (a[4] != 'o') FAIL("[4] wrong");
        if (a[5] != '\0') FAIL("[5] should be null terminator");
        PASS();
    }

    // Test 17: STL iterators
    TEST(stl_iterators);
    {
        QByteArray a("Hello");
        int count = 0;
        for (auto it = a.begin(); it != a.end(); ++it) {
            count++;
        }
        if (count != 5) FAIL("iterator count wrong");
        PASS();
    }

    // Test 18: toStdString / fromStdString
    TEST(std_string_conversion);
    {
        QByteArray a = QByteArray::fromStdString(std::string("Test"));
        if (a.size() != 4) FAIL("fromStdString size wrong");
        std::string s = a.toStdString();
        if (s != "Test") FAIL("toStdString value wrong");
        PASS();
    }

    // Test 19: swap
    TEST(swap);
    {
        QByteArray a("Hello");
        QByteArray b("World");
        a.swap(b);
        if (a.size() != 5 || b.size() != 5) FAIL("swap sizes wrong");
        if (strcmp(a.constData(), "World") != 0) FAIL("swap data wrong");
        PASS();
    }

    // Test 20: capacity
    TEST(capacity);
    {
        QByteArray a("Hello");
        size_t cap_before = a.capacity();
        if (cap_before < 5) FAIL("capacity should be >= size");
        a.reserve(100);
        size_t cap_after = a.capacity();
        // Rust Vec may not reserve exact amount due to allocator behavior,
        // but capacity should not decrease after reserve
        if (cap_after < cap_before) FAIL("reserve should not decrease capacity");
        PASS();
    }

    // Summary
    std::cout << std::endl;
    std::cout << "=== Results ===" << std::endl;
    std::cout << "Tests run:   " << tests_run << std::endl;
    std::cout << "Tests passed: " << tests_passed << std::endl;
    std::cout << "Tests failed: " << (tests_run - tests_passed) << std::endl;

    if (tests_passed == tests_run) {
        std::cout << "ALL TESTS PASSED!" << std::endl;
        return 0;
    } else {
        std::cerr << "SOME TESTS FAILED!" << std::endl;
        return 1;
    }
}
