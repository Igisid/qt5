#!/usr/bin/env bash
# Run the same core-reference application built against both distribution
# formats and compare normalized output.  Functional results must match;
# build configuration must not change what the public API reports.
set -euo pipefail
export LC_ALL=C

if [ "$#" -ne 2 ]; then
    echo "usage: $0 <core_reference_shared> <core_reference_static>" >&2
    exit 2
fi

shared=$1
static=$2
[ -x "$shared" ] || { echo "FAIL: $shared is not executable" >&2; exit 1; }
[ -x "$static" ] || { echo "FAIL: $static is not executable" >&2; exit 1; }

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/qtrust-core-reference.XXXXXX")
trap 'rm -rf "$tmpdir"' EXIT

"$shared" > "$tmpdir/shared.out"
"$static" > "$tmpdir/static.out"

# Normalize trailing whitespace/line endings only; no semantic filtering.
normalize() {
    sed -e 's/[[:space:]]*$//' -e 's/\r$//' "$1"
}
normalize "$tmpdir/shared.out" > "$tmpdir/shared.norm"
normalize "$tmpdir/static.out" > "$tmpdir/static.norm"

if ! diff -u "$tmpdir/shared.norm" "$tmpdir/static.norm"; then
    echo "FAIL: shared and static reference output differs" >&2
    exit 1
fi

if ! grep -q '^Summary: .* failed' "$tmpdir/static.norm"; then
    echo "FAIL: reference output has no summary line" >&2
    exit 1
fi

echo "OK: core_reference_shared and core_reference_static produce identical output"
printf '    %s\n' "$(tail -n 1 "$tmpdir/static.norm")"
