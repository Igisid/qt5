#!/bin/sh
# Runs the Rust and reference Qt differential executables and compares their
# normalized stdout output.
set -u

if [ "$#" -ne 2 ]; then
    echo "usage: $0 /path/to/core_value_diff_rust /path/to/core_value_diff_reference" >&2
    exit 2
fi

rust_exe=$1
reference_exe=$2
tmpdir=$(mktemp -d) || exit 2
trap 'rm -rf "$tmpdir"' EXIT

export LC_ALL=C

"$rust_exe" >"$tmpdir/rust.out" 2>"$tmpdir/rust.err"
rust_status=$?
"$reference_exe" >"$tmpdir/reference.out" 2>"$tmpdir/reference.err"
reference_status=$?

if [ "$rust_status" -ne 0 ] || [ "$reference_status" -ne 0 ]; then
    echo "differential: executable failure (rust=$rust_status reference=$reference_status)" >&2
    if [ -s "$tmpdir/rust.err" ]; then
        echo "--- rust stderr ---" >&2
        cat "$tmpdir/rust.err" >&2
    fi
    if [ -s "$tmpdir/reference.err" ]; then
        echo "--- reference stderr ---" >&2
        cat "$tmpdir/reference.err" >&2
    fi
    exit 1
fi

if ! diff -u "$tmpdir/reference.out" "$tmpdir/rust.out"; then
    echo "differential: normalized outputs differ" >&2
    exit 1
fi

lines=$(wc -l <"$tmpdir/rust.out" | tr -d ' ')
echo "differential: normalized outputs match ($lines lines)"
