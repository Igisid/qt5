#!/usr/bin/env bash
# Verifies the static distribution contract on Linux:
#   * libqtrust_qtcore.a is a real ar archive containing both C++ wrappers
#     and the embedded Rust runtime
#   * test executables do NOT depend on libqtrust_qtcore.so or system QtCore
#   * every FFI symbol used by the public inline headers is defined locally
#   * no internal Rust symbols remain unresolved
set -euo pipefail
export LC_ALL=C

if ! command -v readelf >/dev/null 2>&1 || ! command -v nm >/dev/null 2>&1 \
   || ! command -v ldd >/dev/null 2>&1; then
    echo "verify_static_dependencies: ELF inspection tools not available; skipping"
    exit 0
fi

if [ "$#" -lt 2 ]; then
    echo "usage: $0 /path/to/libqtrust_qtcore.a /path/to/test-executable ..." >&2
    exit 2
fi

archive=$1
shift
status=0
fail() {
    echo "FAIL: $*" >&2
    status=1
}

if [ ! -f "$archive" ]; then
    echo "FAIL: static archive not found at $archive" >&2
    exit 1
fi

magic=$(head -c 8 "$archive" 2>/dev/null || true)
if [ "$magic" != '!<arch>' ]; then
    fail "static library is not an ar archive"
fi

archive_symbols=$(nm -g --defined-only "$archive" 2>/dev/null || true)
for sym in qba_new qba_equal qstr_new qstr_to_utf8 qdate_new qtime_add_secs \
           qdatetime_from_msecs_since_epoch qvar_from_type qmt_init_registry \
           qmt_register_type qobject_register qobject_begin_destroy; do
    if ! grep -Eq "[[:space:]]${sym}\$" <<< "$archive_symbols"; then
        fail "merged archive is missing symbol '$sym'"
    fi
done

for exe in "$@"; do
    name=$(basename "$exe")
    if [ ! -x "$exe" ]; then
        fail "$name is not an executable at $exe"
        continue
    fi

    dynamic=$(readelf -d "$exe" 2>/dev/null || true)
    needed=$(printf '%s\n' "$dynamic" \
        | sed -nE 's/.*\(NEEDED\).*\[(.*)\]/\1/p')
    if printf '%s\n' "$needed" | grep -Eq 'libqtrust_qtcore\.so|libQt[0-9]*Core|libqt_core\.so'; then
        fail "$name needs a shared QtCore/qtrust library:"
        printf '%s\n' "$needed" >&2
    fi

    ldd_out=$(ldd "$exe" 2>&1 || true)
    if grep -q 'not found' <<< "$ldd_out"; then
        fail "$name has unresolved shared library dependencies:"
        printf '%s\n' "$ldd_out" >&2
    fi
    if printf '%s\n' "$ldd_out" | grep -Eq 'libQt[0-9]*Core|libqt_core\.so'; then
        fail "$name resolves a system QtCore/libqt_core library"
    fi

    defined=$(nm --defined-only "$exe" 2>/dev/null || true)
    if ! grep -Eq '[[:space:]](qba_|qstr_|qdate_|qtime_|qdatetime_|qvar_|qmt_|qobject_)' \
        <<< "$defined"; then
        fail "$name does not define any statically linked Rust FFI symbol"
    fi

    undefined=$(nm -u "$exe" 2>/dev/null || true)
    if grep -Eq '[[:space:]](qba_|qstr_|qdate_|qtime_|qdatetime_|qvar_|qmt_|qobject_)' \
        <<< "$undefined"; then
        fail "$name has unresolved QTRust FFI symbols:"
        printf '%s\n' "$undefined" | grep -E 'qba_|qstr_|qdate_|qtime_|qdatetime_|qvar_|qmt_|qobject_' >&2
    fi
    if grep -Eq '[[:space:]](_RNv|_RINv|__rust_)' <<< "$undefined"; then
        fail "$name has unresolved internal Rust symbols:"
        printf '%s\n' "$undefined" | grep -E '_RNv|_RINv|__rust_' >&2
    fi

    rpaths=$(printf '%s\n' "$dynamic" \
        | sed -nE 's/.*\((RPATH|RUNPATH)\).*\[(.*)\]/\2/p')
    if [ -n "$rpaths" ]; then
        while IFS= read -r rpath; do
            [ -n "$rpath" ] || continue
            case "$rpath" in
                '$ORIGIN'|'$ORIGIN/'*) ;;
                *) fail "$name has non-relocatable RPATH/RUNPATH '$rpath'" ;;
            esac
        done <<< "$rpaths"
    fi
done

if [ "$status" -eq 0 ]; then
    echo "OK: $(basename "$archive") embeds the Rust runtime and all static consumers are self-contained"
fi
exit "$status"
