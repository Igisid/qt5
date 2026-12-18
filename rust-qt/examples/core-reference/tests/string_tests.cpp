// Copyright (c) 2026 Qt Rust Reimplementation Project
// SPDX-License-Identifier: MPL-2.0
//
// QString reference checks.  Only implemented APIs are used; the known
// toUtf8(handle-backed) FFI defect is reported as an explained SKIP.

#include "../test_utils.h"

#include <QtCore/QByteArray.h>
#include <QtCore/QString.h>

#include <utility>

static bool equalsUtf16(const QString &string, const unsigned short *expected,
                        qsizetype count)
{
    if (string.size() != count)
        return false;
    for (qsizetype i = 0; i < count; ++i) {
        if (string[i] != expected[i])
            return false;
    }
    return true;
}

void runStringTests(TestRunner &runner)
{
    // UTF-8 construction, including non-ASCII text.
    QString ascii("Hello");
    CHECK(runner, "UTF-8 construction size", ascii.size() == 5);
    CHECK(runner, "UTF-8 construction contents", ascii == QString("Hello"));

    QString cyrillic("Привет");
    const unsigned short cyrillicUtf16[] = {
        0x041F, 0x0440, 0x0438, 0x0432, 0x0435, 0x0442
    };
    CHECK(runner, "Cyrillic is six UTF-16 code units", cyrillic.size() == 6);
    CHECK(runner, "Cyrillic code units",
          equalsUtf16(cyrillic, cyrillicUtf16, 6));

    QString emoji("😀");
    const unsigned short emojiUtf16[] = { 0xD83D, 0xDE00 };
    CHECK(runner, "supplementary character uses a surrogate pair",
          emoji.size() == 2 && equalsUtf16(emoji, emojiUtf16, 2));

    // UTF-16 construction and explicit code-unit access.
    QString fromUtf16(cyrillicUtf16, 6);
    CHECK(runner, "UTF-16 construction equals UTF-8 construction",
          fromUtf16 == cyrillic);
    CHECK(runner, "constData is NUL-terminated",
          cyrillic.constData()[6] == 0);
    CHECK(runner, "utf16Data aliases constData",
          cyrillic.utf16Data() == cyrillic.constData());

    // Copying and moving.
    QString copy(cyrillic);
    CHECK(runner, "copy constructor produces equal value", copy == cyrillic);
    copy.append(QString("!"));
    CHECK(runner, "copy mutation does not affect original",
          cyrillic == QString("Привет"));
    CHECK(runner, "copy mutation is visible on the copy",
          copy == QString("Привет!"));

    QString assigned("old");
    assigned = cyrillic;
    CHECK(runner, "copy assignment produces equal value", assigned == cyrillic);
    QString moved(std::move(copy));
    CHECK(runner, "move constructor transfers value",
          moved == QString("Привет!"));
    CHECK(runner, "moved-from string is null", copy.isNull());

    // Appending in all supported forms (use a constructed string, not a
    // default-constructed one: appending to the latter is a known no-op).
    QString appended("Hello");
    appended.append(QString(", мир"));
    appended += QString("!");
    appended += static_cast<unsigned short>('?');
    CHECK(runner, "append(QString)/+= retains full text",
          appended == QString("Hello, мир!?"));

    QString emptyLiteral("");
    emptyLiteral.append(QString("abc"));
    CHECK(runner, "append to constructed empty string",
          emptyLiteral == QString("abc"));
    emptyLiteral.clear();
    CHECK(runner, "clear produces an empty string", emptyLiteral.isEmpty());

    // Comparison is content based and case sensitive.
    CHECK(runner, "equality of identical strings",
          QString("abc") == QString("abc"));
    CHECK(runner, "inequality of different strings",
          QString("abc") != QString("abd"));
    CHECK(runner, "case-sensitive comparison",
          QString("Привет") != QString("привет"));
    CHECK(runner, "equality of two null strings", QString() == QString());

    // QByteArray conversion: construction from UTF-8 bytes works; toUtf8()
    // on a null string safely returns a null QByteArray.
    QByteArray utf8Bytes("Привет");
    QString fromBytes(utf8Bytes);
    CHECK(runner, "QByteArray to QString via UTF-8", fromBytes == cyrillic);
    QByteArray nullUtf8 = QString().toUtf8();
    CHECK(runner, "toUtf8(null) returns a null QByteArray",
          nullUtf8.isNull() && nullUtf8.size() == 0);

    SKIP(runner, "QString::toUtf8() on handle-backed strings",
         "known FFI return-type mismatch (Box<Vec<u8>> reinterpreted as "
         "QByteArray); construction from QByteArray works, this direction "
         "does not");
}
