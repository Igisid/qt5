// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// Tiny, dependency-free test runner used by the permanent core-reference
// example.  Deliberately does not use assert(): Release builds define NDEBUG
// and would silently drop checks.

#ifndef QTRUST_CORE_REFERENCE_TEST_UTILS_H
#define QTRUST_CORE_REFERENCE_TEST_UTILS_H

#include <cstdio>

class TestRunner {
public:
    void section(const char *name)
    {
        std::printf("\n[%s]\n", name);
    }

    void check(const char *name, bool condition, const char *file = nullptr,
               int line = 0)
    {
        if (condition) {
            ++m_passed;
            std::printf("PASS: %s\n", name);
        } else {
            ++m_failed;
            std::printf("FAIL: %s (%s:%d)\n", name, file ? file : "-", line);
        }
    }

    void skip(const char *name, const char *reason)
    {
        ++m_skipped;
        std::printf("SKIP: %s - %s\n", name, reason);
    }

    int failed() const { return m_failed; }

    int summary() const
    {
        std::printf("\nSummary: %d passed, %d failed, %d skipped\n",
                    m_passed, m_failed, m_skipped);
        return m_failed == 0 ? 0 : 1;
    }

private:
    int m_passed = 0;
    int m_failed = 0;
    int m_skipped = 0;
};

#define CHECK(runner, name, condition) \
    (runner).check((name), (condition), __FILE__, __LINE__)
#define SKIP(runner, name, reason) (runner).skip((name), (reason))

// Every test file exports one function with this signature.  Adding a new
// test section only requires a declaration in main.cpp and a new .cpp file.
using TestSection = void (*)(TestRunner &);

#endif // QTRUST_CORE_REFERENCE_TEST_UTILS_H
