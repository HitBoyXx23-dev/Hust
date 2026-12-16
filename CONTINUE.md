# CONTINUE.md

## Current state
- Shipped interpreter version string: 0.8.30 (not a new binary release).
- Native bootstrap: Windows x64 GNU assembly, with interpreter core, CLI and Rust source translator. Canonical Hust sources exist but are not yet executable by the bootstrap.
- Existing README documents functions, recursion, integer/string expressions, lists, control flow and interpolation. These capabilities have not been reverified in this session.
- No Python requirement for building or running Hust.

## Changes this cycle
- All development commits go directly to `main`; no feature branches unless the maintainer requests them.
- Native interpreter now checks integer division and remainder for zero divisors and signed division overflow. Fatal errors print a diagnostic and exit with code 1 instead of returning zero or triggering a CPU arithmetic fault.
- Added `tests/test_arithmetic.ps1`: eight Windows regression cases for successful and failed division/remainder. Native execution remains unverified; rebuild before running the tests.
- Re-ran the shell build regression tests: all four passed.
- bin/build_hust_interpreter.sh stages objects and linked executable in a unique bin/.hust-build.* directory. It cleans up on exit, supports AS/LD overrides and publishes the new executable only after a successful nonempty link.
- tests/test_build_interpreter.sh covers assembler failure, linker failure, successful publishing and concurrent builds with a mock toolchain.
- Both scripts passed shell syntax checks; all four mock-toolchain regression cases passed locally.
- No native executable was rebuilt or released.

## Build and test
Windows MSYS2 with mingw-w64 binutils: `bin\build_hust_interpreter.bat`.
Linux/WSL with mingw-w64 binutils: `sh bin/build_hust_interpreter.sh`.
Build orchestration tests: `sh tests/test_build_interpreter.sh` (POSIX shell and standard utilities, no Python).
After rebuilding, run arithmetic tests from PowerShell: `powershell -NoProfile -File tests/test_arithmetic.ps1`.
Run a smoke program on Windows: `bin\HustInterpreter.exe examples\language-tour\main.hs`.

## Known bugs and next priorities
1. Establish a real Windows x64 CI baseline: rebuild and run end-to-end positive and negative language tests before changing compiler semantics. The repository could not be cloned in the current execution environment; mingw-w64 and Wine were unavailable. Full audit and preexisting tests remain pending.
2. In runtime/native/hust_interp_core_win64.asm, hi_alloc returns the arena base when exhausted, risking overwritten values. Replace with a defined fatal allocation failure; test boundary and exhaustion cases. Handle initial HeapAlloc failure and review arena lifetime.
3. Verify the new fatal arithmetic error paths with the Windows tests. General interpreter return-status propagation, type checks, and other integer arithmetic overflow handling remain pending.
4. Audit Windows x64 ABI stack alignment and nonvolatile register preservation across calls, especially hi_call_function.
5. Expand negative parser/type tests and distinguish implemented semantics from canonical but unexecutable source.
6. Progress toward a typed native compiler, ownership analysis, standard library, package tools and eventual self-hosting. Benchmark only equivalent verified programs.

## Scope
This cycle prioritized build reliability and fatal arithmetic diagnostics. Arithmetic assembly changes are source-reviewed but not yet compiled or run on Windows. Windows batch build parity, native tests, full repository inventory, benchmarks, release packaging and substantive compiler improvements remain incomplete. Preserve existing files and working features.
