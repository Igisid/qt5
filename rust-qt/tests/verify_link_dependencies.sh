#!/bin/sh
# Verifies that every test executable links the Rust qt-core implementation
# and does not dynamically link a system QtCore library.
set -eu

if ! command -v ldd >/dev/null 2>&1 || ! command -v nm >/dev/null 2>&1; then
    echo "verify_link_dependencies: ldd/nm not available; skipping"
    exit 0
fi

if [ "$#" -eq 0 ]; then
    echo "usage: $0 /path/to/test-executable ..." >&2
    exit 2
fi

status=0
for exe in "$@"; do
    name=$(basename "$exe")
    ok=1

    if [ ! -x "$exe" ]; then
        echo "FAIL: $name is not an executable at $exe" >&2
        status=1
        continue
    fi

    qt_lines=$(ldd "$exe" 2>/dev/null | grep -Ei 'libQt[0-9]*Core' || true)
    if [ -n "$qt_lines" ]; then
        echo "FAIL: $name links a system QtCore library:" >&2
        echo "$qt_lines" >&2
        ok=0
    fi

    if ! nm "$exe" 2>/dev/null | grep -Eq ' (qba|qstr|qmt|qvar|qdate|qtime|qdatetime|qobject)_'; then
        echo "FAIL: $name has no Rust Qt Core FFI symbols" >&2
        ok=0
    fi

    if [ "$ok" -eq 1 ]; then
        echo "OK: $name uses Rust qt-core symbols and no system QtCore"
    else
        status=1
    fi
done

exit "$status"
