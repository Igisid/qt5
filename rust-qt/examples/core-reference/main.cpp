// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// Permanent Qt Core reference application.
//
// This executable is built twice from the same sources: once against
// QTRust::CoreShared and once against QTRust::CoreStatic.  It uses only the
// public compatibility headers; no Rust FFI details appear here.

#include "test_utils.h"

#include <cstdio>

void runByteArrayTests(TestRunner &runner);
void runStringTests(TestRunner &runner);
void runMetaTypeTests(TestRunner &runner);
void runVariantTests(TestRunner &runner);
void runDateTimeTests(TestRunner &runner);
void runObjectTests(TestRunner &runner);

int main()
{
    TestRunner runner;

    std::printf("QTRust Core Reference Application\n");
    std::printf("=================================\n");

    runner.section("QByteArray");
    runByteArrayTests(runner);

    runner.section("QString");
    runStringTests(runner);

    runner.section("QMetaType");
    runMetaTypeTests(runner);

    runner.section("QVariant");
    runVariantTests(runner);

    runner.section("QDate / QTime / QDateTime");
    runDateTimeTests(runner);

    runner.section("QObject");
    runObjectTests(runner);

    return runner.summary();
}
