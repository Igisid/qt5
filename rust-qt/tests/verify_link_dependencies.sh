#!/usr/bin/env bash
# Verifies that test executables dynamically link libqtrust_qtcore.so and do
# not link a system QtCore library or the internal Rust static archive.
set -euo pipefail
export LC_ALL=C

if ! command -v ldd >/dev/null 2>&1 || ! command -v readelf >/dev/null 2>&1 \
   || ! command -v nm >/dev/null 2>&1; then
    echo "verify_link_dependencies: ldd/readelf/nm not available; skipping"
    exit 0
fi

if [ "$#" -lt 2 ]; then
    echo "usage: $0 /path/to/libqtrust_qtcore.so /path/to/test-executable ..." >&2
    exit 2
fi

lib=$1
shift
if [ ! -e "$lib" ]; then
    echo "FAIL: shared library not found at $lib" >&2
    exit 1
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

    dynamic=$(readelf -d "$exe" 2>/dev/null || true)
    needed=$(printf '%s\n' "$dynamic" \
        | sed -n 's/.*(NEEDED).*\[\(.*\)\].*/\1/p')

    if printf '%s\n' "$needed" | grep -Eq 'libQt[0-9]*Core|libqt_core\.so'; then
        echo "FAIL: $name directly needs a QtCore/libqt_core shared library:" >&2
        printf '%s\n' "$needed" >&2
        ok=0
    fi
    if ! grep -qx 'libqtrust_qtcore.so.1' <<< "$needed"; then
        echo "FAIL: $name does not have NEEDED libqtrust_qtcore.so.1" >&2
        printf '%s\n' "$needed" >&2
        ok=0
    fi

    ldd_out=$(ldd "$exe" 2>&1 || true)
    if grep -q 'not found' <<< "$ldd_out"; then
        echo "FAIL: $name has unresolved shared library dependencies:" >&2
        printf '%s\n' "$ldd_out" >&2
        ok=0
    fi
    if printf '%s\n' "$ldd_out" | grep -Eq 'libQt[0-9]*Core|libqt_core\.so'; then
        echo "FAIL: $name resolves a system QtCore/libqt_core library:" >&2
        printf '%s\n' "$ldd_out" | grep -E 'libQt[0-9]*Core|libqt_core\.so' >&2
        ok=0
    fi
    if ! printf '%s\n' "$ldd_out" \
        | grep -Eq 'libqtrust_qtcore\.so\.1 => .*/libqtrust_qtcore\.so\.1(\.0\.0)? \(0x'; then
        echo "FAIL: $name does not resolve libqtrust_qtcore.so.1:" >&2
        printf '%s\n' "$ldd_out" | grep 'qtrust' >&2 || true
        ok=0
    fi

    # The executable must reference the shared library dynamically (either the
    # C ABI used by inline wrappers or out-of-line public C++ wrappers such as
    # QObject in qobject_test).
    dyn_undef=$(nm -D --undefined-only "$exe" 2>/dev/null || true)
    if ! grep -Eq '\b(qba_|qstr_|qdate_|qtime_|qdatetime_|qvar_|qmt_|qobject_|_ZN7QObject|_ZNK7QObject|_ZN11QObjectData|_ZNK11QObjectData|_ZN9QMetaType|_ZNK9QMetaType|_ZN8QVariant|_ZNK8QVariant)' <<< "$dyn_undef"; then
        echo "FAIL: $name has no dynamic undefined references to libqtrust_qtcore" >&2
        ok=0
    fi

    defined_ffi=$(nm "$exe" 2>/dev/null \
        | awk '$2 ~ /^[TDBR]$/ && $3 ~ /^(qba_|qstr_|qdate_|qtime_|qdatetime_|qvar_|qmt_|qobject_|rust_eh_personality)/ {print $3}' \
        | head -5 || true)
    if [ -n "$defined_ffi" ]; then
        echo "FAIL: $name contains local definitions of Rust FFI symbols (statically embedded runtime?):" >&2
        printf '%s\n' "$defined_ffi" >&2
        ok=0
    fi

    rpaths=$(printf '%s\n' "$dynamic" \
        | sed -nE 's/.*\((RPATH|RUNPATH)\).*\[(.*)\]/\2/p')
    if [ -n "$rpaths" ]; then
        while IFS= read -r rpath; do
            [ -n "$rpath" ] || continue
            case "$rpath" in
                '$ORIGIN'|'$ORIGIN/'*) ;;
                *)
                    echo "FAIL: $name has non-relocatable build RPATH/RUNPATH '$rpath'" >&2
                    ok=0
                    ;;
            esac
        done <<< "$rpaths"
    fi

    if [ "$ok" -eq 1 ]; then
        echo "OK: $name dynamically links libqtrust_qtcore.so.1 and has no system QtCore dependency"
    else
        status=1
    fi
done

exit "$status"
