# WinHust development handoff

Updated: 2026-12-15

## Project

WinHust is a Hust-language remake/extension of WinRust for Windows 10 and 11 x64. The first additions are dedicated Photo Explorer and Video Explorer applications.

## Repository state

- Staged in the Hust repository at `projects/winhust/`.
- Development branch: `winhust/bootstrap`.
- Hust main branch is unchanged by this project branch.
- WinRust reference: https://github.com/Lemxy/WinRust
- Hust toolchain: https://github.com/HitBoyXx23-dev/Hust

## What exists

- Project README and architecture.
- Initial shared data models.
- Hust source-level entry points for Explorer, Photos, and Videos.
- Native API contract for filesystem, Win32 windowing, WIC, and Media Foundation.
- Porting and performance plans.

## What does not exist yet

- No WinHust.exe has been built.
- No Windows GUI has been run or tested.
- No Rust-to-Hust conversion of the complete WinRust tree has been validated.
- The current Hust interpreter cannot execute the GUI source.
- Native compiler/FFI/runtime support required by this application is not complete.

Do not describe these source files as a finished or compiled application.

## Important Hust constraint

The current Hust Language License 1.0 allows writing and distributing programs in Hust, but prohibits modifying the Hust toolchain or distributing a modified toolchain. Keep WinHust as an application project. Do not patch the compiler, interpreter, assembler, standard library, or native runtime under the current license. If toolchain changes become essential, first have the Hust copyright holder publish an appropriate license revision or separate written authorization.

## Next implementation steps

1. Complete and test the native Windows x64 compiler and FFI contract under the applicable Hust license.
2. Implement the small Win32 window/event bridge described in `docs/NATIVE_CONTRACT.md`.
3. Implement filesystem enumeration, metadata, file operations, and Recycle Bin integration.
4. Implement WIC image decode, EXIF transforms, scaling, and thumbnail cancellation.
5. Implement Media Foundation playback, seeking, subtitles, and device selection.
6. Build a portable app that leaves the Windows shell untouched.
7. Add automated tests for navigation, stale decode cancellation, media errors, and file-operation failures.
8. Benchmark against WinRust on the same machine before making speed or memory claims.
9. Add the installer only after install/uninstall/recovery tests pass.

## Performance rules

- Treat the 2x speed goal as a measured stretch target, not a guaranteed property of Hust.
- Measure median and p95 latency, cold and warm caches, private working set, and idle CPU.
- Avoid polling. Prefer Windows messages, IO completion, file notifications, and media callbacks.
- Bound thumbnail queues and caches. Release decoded images when tabs close.
- Never disable Windows Search or change the active Windows shell in the portable milestone.

## Build status

Blocked pending a complete native Hust compiler and Windows API/media runtime. There is intentionally no fake build script that claims to produce a working executable.
