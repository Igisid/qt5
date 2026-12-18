#!/usr/bin/env bash
# Stages an installation of qtrust_qtcore, builds an independent out-of-source
# consumer against only the installed CMake package/headers/library, verifies
# that no development build/source path is used, and runs two different
# consumer executables repeatedly.
set -euo pipefail
export LC_ALL=C

CMAKE=${CMAKE:-cmake}
BUILD_DIR=""
SOURCE_DIR=""
DEV_SOURCE_DIR=""
CONFIG=""
WORK_DIR=""
VARIANT="shared"

usage() {
    cat <<'EOF'
Usage: verify_installed_consumer.sh --cmake PATH --build-dir DIR \
           --source-dir DIR --dev-source-dir DIR [--variant shared|static] \
           [--config CONFIG] [--work-dir DIR]
EOF
}

while [ "$#" -gt 0 ]; do
    case "$1" in
        --cmake)
            [ "$#" -ge 2 ] || { usage >&2; exit 2; }
            CMAKE=$2
            shift 2
            ;;
        --build-dir)
            [ "$#" -ge 2 ] || { usage >&2; exit 2; }
            BUILD_DIR=$2
            shift 2
            ;;
        --source-dir)
            [ "$#" -ge 2 ] || { usage >&2; exit 2; }
            SOURCE_DIR=$2
            shift 2
            ;;
        --dev-source-dir)
            [ "$#" -ge 2 ] || { usage >&2; exit 2; }
            DEV_SOURCE_DIR=$2
            shift 2
            ;;
        --config)
            [ "$#" -ge 2 ] || { usage >&2; exit 2; }
            CONFIG=$2
            shift 2
            ;;
        --work-dir)
            [ "$#" -ge 2 ] || { usage >&2; exit 2; }
            WORK_DIR=$2
            shift 2
            ;;
        --variant)
            [ "$#" -ge 2 ] || { usage >&2; exit 2; }
            VARIANT=$2
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

[ -n "$BUILD_DIR" ] || { echo "--build-dir is required" >&2; exit 2; }
[ -n "$SOURCE_DIR" ] || { echo "--source-dir is required" >&2; exit 2; }
[ -n "$DEV_SOURCE_DIR" ] || { echo "--dev-source-dir is required" >&2; exit 2; }
[ -d "$BUILD_DIR" ] || { echo "build dir not found: $BUILD_DIR" >&2; exit 2; }
[ -d "$SOURCE_DIR" ] || { echo "consumer source dir not found: $SOURCE_DIR" >&2; exit 2; }
case "$VARIANT" in
    shared|static) ;;
    *) echo "invalid --variant '$VARIANT'" >&2; exit 2 ;;
esac

BUILD_DIR=$(cd "$BUILD_DIR" && pwd)
SOURCE_DIR=$(cd "$SOURCE_DIR" && pwd)
DEV_SOURCE_DIR=$(cd "$DEV_SOURCE_DIR" && pwd)

cleanup=0
if [ -z "$WORK_DIR" ]; then
    WORK_DIR=$(mktemp -d "${TMPDIR:-/tmp}/qtrust-installed-consumer.XXXXXX")
    cleanup=1
else
    rm -rf "$WORK_DIR"
    mkdir -p "$WORK_DIR"
fi
trap '[ "$cleanup" -eq 1 ] && rm -rf "$WORK_DIR"' EXIT

PREFIX="$WORK_DIR/prefix"
CONSUMER_SRC="$WORK_DIR/consumer-src"
CONSUMER_BUILD="$WORK_DIR/consumer-build"
mkdir -p "$PREFIX" "$CONSUMER_BUILD"
cp -R "$SOURCE_DIR" "$CONSUMER_SRC"

install_args=(--install "$BUILD_DIR" --prefix "$PREFIX")
if [ -n "$CONFIG" ]; then
    install_args+=(--config "$CONFIG")
fi
echo "==> staging install into $PREFIX"
"$CMAKE" "${install_args[@]}" > "$WORK_DIR/install.log" 2>&1 \
    || { cat "$WORK_DIR/install.log" >&2; exit 1; }

LIBDIR=""
if [ "$VARIANT" = "shared" ]; then
    SHARED_LIB=$(find "$PREFIX" -type f -name 'libqtrust_qtcore.so.1.0.0' | head -n 1)
    [ -n "$SHARED_LIB" ] \
        || { echo "FAIL: installed libqtrust_qtcore.so.1.0.0 not found" >&2; exit 1; }
    LIBDIR=$(dirname "$SHARED_LIB")
    [ -L "$LIBDIR/libqtrust_qtcore.so.1" ] \
        || { echo "FAIL: missing libqtrust_qtcore.so.1 symlink in installed tree" >&2; exit 1; }
    [ -L "$LIBDIR/libqtrust_qtcore.so" ] \
        || { echo "FAIL: missing libqtrust_qtcore.so symlink in installed tree" >&2; exit 1; }
    # A combined build legitimately installs libqtrust_qtcore.a as well; the
    # important invariant is that no internal, unmerged Cargo archive leaks
    # into the install tree.
    if find "$PREFIX" -name 'libqt_core.a' -print -quit | grep -q .; then
        echo "FAIL: installed tree contains the internal unmerged Rust archive" >&2
        exit 1
    fi
else
    STATIC_LIB=$(find "$PREFIX" -type f -name 'libqtrust_qtcore.a' | head -n 1)
    [ -n "$STATIC_LIB" ] \
        || { echo "FAIL: installed libqtrust_qtcore.a not found" >&2; exit 1; }
    LIBDIR=$(dirname "$STATIC_LIB")
    [ "$(head -c 8 "$STATIC_LIB")" = '!<arch>' ] \
        || { echo "FAIL: installed libqtrust_qtcore.a is not an ar archive" >&2; exit 1; }
    archive_symbols=$(nm -g --defined-only "$STATIC_LIB" 2>/dev/null || true)
    for sym in qmt_init_registry qba_new qobject_register; do
        grep -Eq "[[:space:]]${sym}\$" <<< "$archive_symbols" \
            || { echo "FAIL: installed static archive is missing $sym" >&2; exit 1; }
    done
    if find "$PREFIX" -name 'libqt_core.a' -print -quit | grep -q .; then
        echo "FAIL: installed tree contains the internal unmerged Rust archive" >&2
        exit 1
    fi
fi
for header in \
    QtCore/QString.h QtCore/QByteArray.h QtCore/QVariant.h QtCore/QObject.h \
    QtCore/QTRUST_EXPORT.h QtCore/QMetaType/QMetaType.h QtCore/QMetaType/qmt_registry.h \
    qt-ffi/QFfiStatus.h; do
    [ -f "$PREFIX/include/$header" ] \
        || { echo "FAIL: missing installed header $header" >&2; exit 1; }
done
if [ -n "$(find "$PREFIX" -name '*_test.cpp' -print -quit)" ]; then
    echo "FAIL: installed tree contains test sources" >&2
    exit 1
fi
if grep -RIl --exclude='*.so*' -F "$BUILD_DIR" "$PREFIX" >/dev/null; then
    echo "FAIL: installed files embed the development build directory" >&2
    exit 1
fi
if grep -RIl --exclude='*.so*' -F "$DEV_SOURCE_DIR" "$PREFIX" >/dev/null; then
    echo "FAIL: installed files embed the development source directory" >&2
    exit 1
fi

echo "==> configuring independent consumer against installed QTRustCore package ($VARIANT)"
if [ "$VARIANT" = "static" ]; then
    CONSUMER_TARGET="QTRust::CoreStatic"
else
    CONSUMER_TARGET="QTRust::CoreShared"
fi
"$CMAKE" -S "$CONSUMER_SRC" -B "$CONSUMER_BUILD" \
    -DCMAKE_BUILD_TYPE=Release \
    -DQTRustCore_TARGET="$CONSUMER_TARGET" \
    -DCMAKE_PREFIX_PATH="$PREFIX" \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
    -DCMAKE_FIND_USE_PACKAGE_REGISTRY=OFF \
    -DCMAKE_FIND_USE_SYSTEM_PACKAGE_REGISTRY=OFF \
    > "$WORK_DIR/configure.log" 2>&1 \
    || { cat "$WORK_DIR/configure.log" >&2; exit 1; }

echo "==> building independent consumer"
"$CMAKE" --build "$CONSUMER_BUILD" --parallel 2 --verbose \
    > "$WORK_DIR/build.log" 2>&1 \
    || { cat "$WORK_DIR/build.log" >&2; exit 1; }

compile_db="$CONSUMER_BUILD/compile_commands.json"
[ -f "$compile_db" ] || { echo "FAIL: compile_commands.json was not generated" >&2; exit 1; }
if grep -q -F "$BUILD_DIR" "$compile_db" || grep -q -F "$BUILD_DIR" "$WORK_DIR/build.log"; then
    echo "FAIL: consumer compile/link commands reference the development build directory" >&2
    exit 1
fi
if grep -q -F "$DEV_SOURCE_DIR" "$compile_db" || grep -q -F "$DEV_SOURCE_DIR" "$WORK_DIR/build.log"; then
    echo "FAIL: consumer compile/link commands reference the development source directory" >&2
    exit 1
fi
if ! grep -q -F -- "-I$PREFIX/include" "$compile_db" \
   && ! grep -q -F -- "-isystem $PREFIX/include" "$compile_db"; then
    echo "FAIL: consumer does not compile against the installed include directory" >&2
    exit 1
fi
targets_file=$(find "$PREFIX" -type f -path '*/cmake/QTRustCore/QTRustCoreTargets.cmake' -print -quit)
[ -n "$targets_file" ] || { echo "FAIL: installed QTRustCoreTargets.cmake not found" >&2; exit 1; }
if ! grep -q 'INTERFACE_COMPILE_FEATURES "cxx_std_20"' "$targets_file"; then
    echo "FAIL: installed QTRustCore targets do not propagate cxx_std_20" >&2
    exit 1
fi
if ! grep -q 'INTERFACE_INCLUDE_DIRECTORIES "\${_IMPORT_PREFIX}/include"' "$targets_file"; then
    echo "FAIL: installed QTRustCore targets do not propagate relocatable include dir" >&2
    exit 1
fi
if [ "$VARIANT" = "static" ]; then
    if ! grep -q 'QTRUST_QT_CORE_STATIC' "$targets_file"; then
        echo "FAIL: installed QTRust::CoreStatic does not define QTRUST_QT_CORE_STATIC" >&2
        exit 1
    fi
    if ! grep -q 'Threads::Threads' "$targets_file"; then
        echo "FAIL: installed QTRust::CoreStatic does not propagate Threads::Threads" >&2
        exit 1
    fi
fi
if grep -q 'libqt_core\.a' "$WORK_DIR/build.log" || grep -q 'libqt_core\.a' "$compile_db"; then
    echo "FAIL: consumer links the Rust static archive directly" >&2
    exit 1
fi
if ! grep -q -F "$PREFIX" "$WORK_DIR/build.log"; then
    echo "FAIL: consumer link command does not use the staged library/package" >&2
    exit 1
fi

for target in consumer_one consumer_two; do
    exe="$CONSUMER_BUILD/$target"
    [ -x "$exe" ] || { echo "FAIL: missing consumer executable $target" >&2; exit 1; }

    dynamic=$(readelf -d "$exe" 2>/dev/null || true)
    if grep -Eq 'libQt[0-9]*Core|libqt_core\.so' <<< "$dynamic"; then
        echo "FAIL: $target links a system QtCore/libqt_core library" >&2
        exit 1
    fi
    if grep -q -F "$BUILD_DIR" <<< "$dynamic"; then
        echo "FAIL: $target embeds the development build directory" >&2
        exit 1
    fi

    ldd_out=$(env -u LD_LIBRARY_PATH ldd "$exe" 2>&1 || true)
    if grep -q 'not found' <<< "$ldd_out"; then
        echo "FAIL: $target has unresolved runtime dependencies:" >&2
        printf '%s\n' "$ldd_out" >&2
        exit 1
    fi

    if [ "$VARIANT" = "shared" ]; then
        if ! grep -q 'libqtrust_qtcore\.so\.1' <<< "$dynamic"; then
            echo "FAIL: $target does not have NEEDED libqtrust_qtcore.so.1" >&2
            exit 1
        fi
        if ! grep -q -F "$LIBDIR/libqtrust_qtcore.so.1" <<< "$ldd_out"; then
            echo "FAIL: $target does not resolve installed libqtrust_qtcore.so.1" >&2
            printf '%s\n' "$ldd_out" | grep qtrust >&2 || true
            exit 1
        fi
        if nm "$exe" 2>/dev/null \
            | awk '$2 ~ /^[TDBR]$/ && $3 ~ /^(qba_|qstr_|qdate_|qtime_|qdatetime_|qvar_|qmt_|qobject_)/ {bad=1} END {exit !bad}'; then
            echo "FAIL: $target defines Rust FFI symbols locally" >&2
            exit 1
        fi
    else
        if grep -q 'libqtrust_qtcore\.so' <<< "$dynamic"; then
            echo "FAIL: $target links the shared distribution in static mode" >&2
            exit 1
        fi
        defined_symbols=$(nm --defined-only "$exe" 2>/dev/null || true)
        if ! grep -Eq '[[:space:]](qba_|qstr_|qdate_|qtime_|qdatetime_|qvar_|qmt_|qobject_)' \
            <<< "$defined_symbols"; then
            echo "FAIL: $target does not define any statically linked Rust FFI symbol" >&2
            exit 1
        fi
        undefined_symbols=$(nm -u "$exe" 2>/dev/null || true)
        if grep -Eq '[[:space:]](qba_|qstr_|qdate_|qtime_|qdatetime_|qvar_|qmt_|qobject_)' \
            <<< "$undefined_symbols"; then
            echo "FAIL: $target has unresolved QTRust FFI symbols" >&2
            exit 1
        fi
    fi
done

echo "==> running consumer executables repeatedly without LD_LIBRARY_PATH"
for iteration in 1 2 3; do
    for target in consumer_one consumer_two; do
        exe="$CONSUMER_BUILD/$target"
        out=$(env -u LD_LIBRARY_PATH "$exe")
        if ! grep -q "$target: installed consumer checks passed" <<< "$out"; then
            echo "FAIL: unexpected output from $target on run $iteration: $out" >&2
            exit 1
        fi
        echo "    run $iteration: $out"
    done
done

echo "OK: staged install and independent installed consumer verified (prefix=$PREFIX)"
