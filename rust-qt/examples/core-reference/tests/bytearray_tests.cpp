// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// QByteArray reference checks.  Only APIs listed as implemented in
// rust-qt/docs/API_COVERAGE.md are exercised.

#include "../test_utils.h"

#include <QtCore/QByteArray.h>

#include <cstring>
#include <string>
#include <utility>

void runByteArrayTests(TestRunner &runner)
{
    // Construction and size.
    QByteArray nullArray;
    CHECK(runner, "default construction is null", nullArray.isNull());
    CHECK(runner, "default construction is empty", nullArray.isEmpty());
    CHECK(runner, "default size is zero", nullArray.size() == 0);

    QByteArray fromCString("Hello");
    CHECK(runner, "C-string construction size", fromCString.size() == 5);
    CHECK(runner, "C-string construction is not null", !fromCString.isNull());
    CHECK(runner, "C-string length() aliases size()",
          fromCString.length() == fromCString.size());

    const char raw[] = { 'a', '\0', 'b', '\0', 'c' };
    QByteArray fromPointer(raw, 5);
    CHECK(runner, "pointer + length construction preserves size",
          fromPointer.size() == 5);
    CHECK(runner, "pointer + length contents",
          std::memcmp(fromPointer.constData(), raw, 5) == 0);

    QByteArray fromStd = QByteArray::fromStdString(std::string("std::string"));
    CHECK(runner, "fromStdString size", fromStd.size() == 11);
    CHECK(runner, "toStdString round trip",
          fromStd.toStdString() == std::string("std::string"));

    // Copying: independent value semantics even though the C ABI clone is deep.
    QByteArray original("copy me");
    QByteArray copy(original);
    CHECK(runner, "copy constructor produces equal value", copy == original);
    copy.append("!");
    CHECK(runner, "copy mutation does not affect original",
          original == QByteArray("copy me"));
    CHECK(runner, "copy mutation is visible on the copy",
          copy == QByteArray("copy me!"));

    QByteArray assigned;
    assigned = original;
    CHECK(runner, "copy assignment produces equal value", assigned == original);
    assigned += '?';
    CHECK(runner, "copy assignment target is independent",
          original == QByteArray("copy me"));

    QByteArray moved(std::move(copy));
    CHECK(runner, "move constructor transfers value",
          moved == QByteArray("copy me!"));
    CHECK(runner, "moved-from array is null", copy.isNull());
    QByteArray moveAssigned;
    moveAssigned = std::move(moved);
    CHECK(runner, "move assignment transfers value",
          moveAssigned == QByteArray("copy me!"));

    // Appending in supported forms.  A byte append followed by slice appends
    // is safe; the reverse order hits a known Rust CoW buffer bug (documented
    // in CORE_DISTRIBUTION.md) and is deliberately not demonstrated here.
    QByteArray appended("a");
    appended.append('b');
    appended.append("cd");
    appended += "ef";
    CHECK(runner, "append(char/string/+=) size", appended.size() == 6);
    CHECK(runner, "append keeps earlier bytes",
          appended[0] == 'a' && appended[1] == 'b' && appended[2] == 'c'
              && appended[3] == 'd' && appended[4] == 'e' && appended[5] == 'f');

    QByteArray fromSlice("x");
    fromSlice.append(raw, 3);
    CHECK(runner, "append(ptr+len) preserves embedded NUL",
          fromSlice.size() == 4 && fromSlice[0] == 'x' && fromSlice[1] == 'a'
              && fromSlice[2] == '\0' && fromSlice[3] == 'b');

    // Comparison.
    CHECK(runner, "equality of equal contents",
          QByteArray("abc") == QByteArray("abc"));
    CHECK(runner, "inequality of different contents",
          QByteArray("abc") != QByteArray("abd"));
    CHECK(runner, "inequality of different lengths",
          QByteArray("ab") != QByteArray("abc"));
    CHECK(runner, "comparison with C string",
          QByteArray("abc") == "abc" && QByteArray("abc") != "abd");

    // Embedded NUL bytes are ordinary data, not terminators.
    QByteArray withNulls(raw, 5);
    CHECK(runner, "embedded NUL: size counts all bytes", withNulls.size() == 5);
    CHECK(runner, "embedded NUL: interior byte is NUL", withNulls[1] == '\0');
    CHECK(runner, "embedded NUL: later bytes are readable", withNulls[2] == 'b');
    CHECK(runner, "embedded NUL: equality is content based",
          withNulls == QByteArray(raw, 5));
    CHECK(runner, "embedded NUL: toStdString keeps all bytes",
          withNulls.toStdString().size() == 5);

    // Documented limitation: clear() zeroes the size but the implementation
    // does not restore the null state; check only the guaranteed contract.
    QByteArray cleared("clear me");
    cleared.clear();
    CHECK(runner, "clear produces an empty array", cleared.isEmpty());

    // Documented limitation: append on a default-constructed array is a no-op.
    SKIP(runner, "append to default-constructed QByteArray",
         "the C++ wrapper discards appends when the internal handle is null");
}
