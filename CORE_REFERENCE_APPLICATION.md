# Core Reference Application

## Purpose

`rust-qt/examples/core-reference/` is the permanent C++ example for the
project. It demonstrates every Qt Core component currently implemented, uses
only the public compatibility headers, and is built twice from the **same**
sources:

- `core_reference_shared` → `QTRust::CoreShared`
- `core_reference_static` → `QTRust::CoreStatic`

It is intended to be the first place a new agent looks when adding a Core API,
and the first place they add a test section for it.

## Directory structure

```text
rust-qt/examples/core-reference/
├── CMakeLists.txt          # two executables, one source list
├── main.cpp                # runner: calls each section, prints summary
├── test_utils.h            # TestRunner: CHECK / SKIP / summary
├── README.md               # short in-tree guide
└── tests/
    ├── bytearray_tests.cpp
    ├── string_tests.cpp
    ├── metatype_tests.cpp
    ├── variant_tests.cpp
    ├── datetime_tests.cpp
    └── object_tests.cpp
```

## Running

From the repository/worktree root:

```bash
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release
cmake --build build/rust-qt --parallel
./build/rust-qt/examples/core-reference/core_reference_shared
./build/rust-qt/examples/core-reference/core_reference_static
```

CTest runs both executables and compares their normalized output:

```bash
ctest --test-dir build/rust-qt -R 'core_reference' --output-on-failure
# core_reference_shared_run, core_reference_static_run,
# core_reference_parity_check
```

Current result (Release and Debug): **164 passed, 0 failed, 4 skipped** in
both modes; outputs are byte-for-byte identical after trailing-whitespace
normalization.

The same directory can be configured as a standalone downstream project after
installing the package:

```bash
cmake -S rust-qt/examples/core-reference -B /tmp/ref-consumer \
      -DCMAKE_PREFIX_PATH=/opt/qtrust
cmake --build /tmp/ref-consumer --parallel
```

It then builds only the variants present in the installed package.

## Test sections

| Section | APIs demonstrated |
|---|---|
| QByteArray | construction (C string, ptr+len, std::string), size/copy/move, append forms, equality, embedded NULs, `toStdString` |
| QString | UTF-8 construction (ASCII, Cyrillic, surrogate pairs), UTF-16 construction, code-unit access, copy/move, append, comparison, `QByteArray` conversion |
| QMetaType | built-in lookup by id/name, type size/alignment/flags, custom type registration, `create`/`destroy`/`equals` |
| QVariant | primitives, `QString`/`QByteArray` storage, `fromValue<T>()`/`value<T>()`, `get_if`, copy/move, type inspection, custom type |
| QDate/QTime/QDateTime | construction, calendar arithmetic, leap years, Julian day, time wrap-around, UTC, fixed offset, epoch conversion, invalid values |
| QObject | construction/destruction, parent-child ownership, child-first deletion, reparenting, cycle rejection |

Explicit, explained SKIPs: appending to a default-constructed QByteArray,
handle-backed `QString::toUtf8()`, named time zones, and `objectName()`.

## Adding a new API test

1. Add a function `void runMyClassTests(TestRunner &)` in
   `tests/myclass_tests.cpp`. It receives a `TestRunner&` and reports with
   `CHECK(runner, "name", condition)` or
   `SKIP(runner, "name", "reason")`.
2. Add the file to `CORE_REFERENCE_SOURCES` in `CMakeLists.txt`.
3. Declare and call the function in `main.cpp` inside a `runner.section(...)`.
4. Use only APIs marked implemented in the relevant
   `rust-qt/docs/*API_COVERAGE.md`. If a behavior is missing, add an explained
   `SKIP` with a reproduction note; do not assert success that does not exist.
5. Rebuild and run both executables; `core_reference_parity_check` must pass.

`TestRunner` counts PASS/FAIL/SKIP independently of `NDEBUG`, so Release
builds keep every check active. A FAIL makes the process return nonzero.

## Why two executables

The sources and the runner are identical; only the linked CMake target
differs. This proves the public API behaves the same whether the Rust runtime
is embedded in a DSO or merged into a static archive, and catches accidental
differences (symbol visibility, duplicate registries, link ordering) early.
