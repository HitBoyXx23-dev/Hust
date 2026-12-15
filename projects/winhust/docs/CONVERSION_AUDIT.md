# Automated conversion audit

The `WinHust Rust-to-Hust conversion audit` GitHub Actions workflow checks out the current public WinRust main branch and runs the checked-in Hust Rust-to-Hust translator over the major application modules.

Converted output is uploaded as the `WinHust-Rust2Hust-Audit` workflow artifact. It is intentionally not committed to this repository because generated output is large, noisy, and requires manual review.

The audit covers Explorer, Photo Viewer, the existing Windows media player, common file helpers, search, Task Manager, the taskbar, and ReShell.

## Important limitations

- The converter is a source translator, not a compiler.
- Translation counters and warnings must be reviewed.
- Rust traits, macros, lifetimes, generics, async code, Windows FFI, and ownership behavior may require manual redesign.
- Generated Hust files are not accepted as a working WinHust build until the native Hust compiler and Windows runtime can compile and run them.
- The workflow checks out the upstream `main` branch. Record the exact upstream commit from the artifact before reviewing or porting generated code.
