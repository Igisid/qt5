# QTRust Core Reference

Permanent C++ reference application for the implemented Qt Core subset.

The same sources build two executables:

- `core_reference_shared` — links `QTRust::CoreShared`
- `core_reference_static` — links `QTRust::CoreStatic`

Quick start (from the repository root):

```bash
cmake -S rust-qt -B build/rust-qt -DCMAKE_BUILD_TYPE=Release
cmake --build build/rust-qt --parallel
./build/rust-qt/examples/core-reference/core_reference_shared
./build/rust-qt/examples/core-reference/core_reference_static
ctest --test-dir build/rust-qt -R core_reference --output-on-failure
```

Each section prints PASS/FAIL/SKIP with a reason; the process returns nonzero
if any required check fails. Both builds currently report
`164 passed, 0 failed, 4 skipped` with identical output.

See `../../CORE_REFERENCE_APPLICATION.md` at the repository root for the
purpose, full section list, extension guide and limitations.
