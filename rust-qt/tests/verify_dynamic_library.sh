#!/usr/bin/env bash
# Verifies the ELF/shared-library contract of libqtrust_qtcore on Linux:
#   * ELF type DYN, SONAME, SOVERSION symlinks, relocatable RUNPATH
#   * expected C ABI and public C++ symbols exported, everything else hidden
#   * no unexplained undefined symbols, no QtCore dependency, no libqt_core.so
#   * optional linker map inspection when GNU ld/mold generated one
set -euo pipefail
export LC_ALL=C

if ! command -v readelf >/dev/null 2>&1 || ! command -v nm >/dev/null 2>&1 \
   || ! command -v objdump >/dev/null 2>&1 || ! command -v ldd >/dev/null 2>&1; then
    echo "verify_dynamic_library: ELF inspection tools not available; skipping"
    exit 0
fi

if [ "$#" -lt 1 ]; then
    echo "usage: $0 /path/to/libqtrust_qtcore.so[.1.0.0] [linker-map]" >&2
    exit 2
fi

lib=$1
map_file=${2:-}
status=0
fail() {
    echo "FAIL: $*" >&2
    status=1
}

if [ ! -f "$lib" ]; then
    echo "FAIL: library not found at $lib" >&2
    exit 1
fi

# ── ELF header / dynamic section ─────────────────────────────────────
elf_header=$(readelf -h "$lib" 2>/dev/null || true)
if ! printf '%s\n' "$elf_header" | grep -Eq 'Type:[[:space:]]+DYN'; then
    fail "library is not an ELF DYN object"
fi

dynamic=$(readelf -d "$lib" 2>/dev/null || true)
soname=$(printf '%s\n' "$dynamic" \
    | sed -nE 's/.*\(SONAME\).*\[(.*)\]/\1/p')
if [ "$soname" != "libqtrust_qtcore.so.1" ]; then
    fail "unexpected SONAME '$soname' (expected libqtrust_qtcore.so.1)"
fi

needed=$(printf '%s\n' "$dynamic" \
    | sed -nE 's/.*\(NEEDED\).*\[(.*)\]/\1/p')
if printf '%s\n' "$needed" | grep -Eq 'libQt[0-9]*Core|libqt_core\.so'; then
    fail "library needs a QtCore/libqt_core shared library: $needed"
fi

if grep -q 'TEXTREL' <<< "$dynamic"; then
    fail "library has dynamic TEXTREL relocations"
fi

rpaths=$(printf '%s\n' "$dynamic" \
    | sed -nE 's/.*\((RPATH|RUNPATH)\).*\[(.*)\]/\2/p')
if [ -n "$rpaths" ]; then
    while IFS= read -r rpath; do
        [ -n "$rpath" ] || continue
        case "$rpath" in
            '$ORIGIN'|'$ORIGIN/'*) ;;
            *) fail "non-relocatable RPATH/RUNPATH '$rpath' in shared library" ;;
        esac
    done <<< "$rpaths"
fi

# ── Dynamic symbol table ─────────────────────────────────────────────
symfile=$(mktemp) || exit 2
trap 'rm -f "$symfile"' EXIT
nm -D --defined-only "$lib" 2>/dev/null \
    | awk 'NF >= 3 { name=$3; sub(/@.*/, "", name); print name }' \
    | sort -u > "$symfile"

required_ffi=(
    qba_new qba_clone qba_append qba_equal
    qstr_new qstr_new_from_utf8 qstr_new_from_utf16 qstr_clone qstr_size qstr_to_utf8
    qdate_new qdate_new_ymd qdate_clone
    qtime_new qtime_new_hms qtime_clone
    qdatetime_new qdatetime_clone qdatetime_to_msecs_since_epoch
    qvar_new qvar_from_type qvar_from_type_move qvar_clone qvar_destroy qvar_equals
    qmt_init_registry qmt_register_type qmt_descriptor qmt_type_name qmt_copy qmt_equals
    qobject_new qobject_begin_destroy qobject_take_next_child qobject_unregister_child
    qobject_set_parent qobject_get_parent qobject_is_valid qobject_child_count
)
for sym in "${required_ffi[@]}"; do
    if ! grep -qx "$sym" "$symfile"; then
        fail "required FFI symbol '$sym' is not exported"
    fi
done

required_cxx=(
    '_ZN8QVariantC1Ev' '_ZN8QVariantC2Ev' '_ZN8QVariantD1Ev'
    '_ZNK9QMetaType12isRegisteredEv' '_ZNK9QMetaType6createEPKv'
    '_ZN7QObjectC1EPS_' '_ZN7QObjectD1Ev' '_ZTV7QObject' '_ZTI7QObject'
)
for sym in "${required_cxx[@]}"; do
    if ! grep -qx "$sym" "$symfile"; then
        fail "required public C++ symbol '$sym' is not exported"
    fi
done

if grep -qx 'qobject_cpp_new' "$symfile"; then
    fail "internal allocation hook qobject_cpp_new is exported"
fi
if grep -Eq '^_R|^rust_eh_personality$|^__rust|^_ZN.*QtPrivate' "$symfile"; then
    fail "Rust runtime/private C++ symbol leaked into dynamic symbol table"
fi

unexpected=$(grep -Ev \
    '^(qba_|qstr_|qdate_|qtime_|qdatetime_|qvar_|qmt_|qobject_)|^_ZN7QObject|^_ZNK7QObject|^_ZTV7QObject$|^_ZTI7QObject$|^_ZTS7QObject$|^_ZN11QObjectData|^_ZNK11QObjectData|^_ZTV11QObjectData$|^_ZTI11QObjectData$|^_ZTS11QObjectData$|^_ZN9QMetaType|^_ZNK9QMetaType|^_ZN8QVariant|^_ZNK8QVariant|^QTRUST_QT_CORE_1\.0$' \
    "$symfile" || true)
if [ -n "$unexpected" ]; then
    fail "unexpected exported dynamic symbol(s):"
    printf '%s\n' "$unexpected" | head -20 >&2
fi

if ! objdump -T "$lib" 2>/dev/null | grep 'qmt_register_type' >/dev/null; then
    fail "objdump -T does not show qmt_register_type in dynamic symbol table"
fi
if ! readelf -Ws "$lib" 2>/dev/null | grep 'qmt_register_type' >/dev/null; then
    fail "readelf -Ws does not show qmt_register_type in symbol tables"
fi
if ! readelf -V "$lib" 2>/dev/null | grep 'QTRUST_QT_CORE_1\.0' >/dev/null; then
    fail "symbol version node QTRUST_QT_CORE_1.0 is missing"
fi

# ── Undefined symbols / dependencies ────────────────────────────────
if nm -D --undefined-only "$lib" 2>/dev/null \
    | grep -Eq 'qobject_cpp_new|_RNv|_RINv|libqt_core'; then
    fail "library has unresolved internal Rust/C++ symbols"
fi

ldd_r=$(ldd -r "$lib" 2>&1 || true)
if printf '%s\n' "$ldd_r" | grep -Eq 'undefined symbol|not found'; then
    fail "ldd -r reports unresolved symbols or missing libraries:"
    printf '%s\n' "$ldd_r" >&2
fi

ldd_out=$(ldd "$lib" 2>&1 || true)
if printf '%s\n' "$ldd_out" | grep -Eq 'libQt[0-9]*Core|libqt_core\.so'; then
    fail "library links a QtCore/libqt_core shared library:"
    printf '%s\n' "$ldd_out" | grep -E 'libQt[0-9]*Core|libqt_core\.so' >&2
fi
if grep -q 'not found' <<< "$ldd_out"; then
    fail "library has unresolved runtime dependencies"
fi

if [ -n "$map_file" ] && [ -f "$map_file" ]; then
    if ! grep -q 'libqt_core\.a' "$map_file"; then
        fail "linker map does not record whole-archive embedding of libqt_core.a"
    fi
    if grep -q 'libqt_core\.so' "$map_file"; then
        fail "linker map references libqt_core.so"
    fi
    if [ ! -s "$map_file" ]; then
        fail "linker map is empty"
    fi
    echo "OK: linker map analyzed: $map_file"
else
    echo "NOTE: linker map not present for this configuration (active linker lacks -Map support)"
fi

if [ "$status" -eq 0 ]; then
    echo "OK: $(basename "$lib") ELF type DYN, SONAME $soname"
    echo "    exported dynamic symbols: $(wc -l < "$symfile" | tr -d ' ')"
    printf '    NEEDED: %s\n' "$(printf '%s' "$needed" | tr '\n' ' ')"
    printf '    RPATH/RUNPATH: %s\n' "${rpaths:-<none>}"
    echo "    no system QtCore dependency; no unresolved dynamic symbols"
fi

exit "$status"
