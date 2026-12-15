# WinHust development handoff

Updated: 2026-12-15

## Project

WinHust is a Hust-language remake/extension of WinRust for Windows 10 and 11 x64. It adds dedicated Photo and Video Explorer libraries to the file manager.

## Repository state

- Staged in the Hust repository at `projects/winhust/`.
- Development branch: `winhust/bootstrap`.
- Latest source commit: `b0a155e37dce0c92a50d53a7d9a3f8c660d17c1b` (see branch for current HEAD).
- Hust main branch is unchanged by this project branch.
- WinRust reference: https://github.com/Lemxy/WinRust
- Hust toolchain: https://github.com/HitBoyXx23-dev/Hust

## What exists

- Project README and architecture.
- Shared file, media-library, photo, and video state models.
- Hust source-level entry points for Explorer, Photos, Videos, and media-library scanning.
- Bounded thumbnail cache with byte budget and visible-item pinning.
- Native API contract for filesystem, Win32 windowing, WIC, and Media Foundation.
- Porting plan, benchmark methodology, conversion audit, and P0 test plan.
- Windows GitHub Actions workflow that runs the existing Rust-to-Hust translator against WinRust source.

## Conversion audit

The Windows conversion workflow completed successfully:
- 104 Rust source files translated.
- 0 file-level conversion failures.
- The translator reported 2,571 unmapped macros, 7,185 closures retained in Rust syntax, 484 pattern-condition cases, 1,464 unsafe blocks, and 269 lifetime annotations dropped.

This proves only that the translator emitted files. It does not mean those files compile. Generated source is a review artifact and must not be copied into the product without manual conversion.

Latest audit run: https://github.com/HitBoyXx23-dev/Hust/actions/runs/49540789471

## What does not exist yet

- No WinHust.exe has been built.
- No Windows GUI has been run or tested.
- No native Win32, WIC, or Media Foundation bridge exists.
- The current Hust interpreter cannot execute the GUI source.
- The full native compiler/FFI/runtime support required by this application is not complete.

Do not describe these source files as a finished or compiled application.

## Important Hust constraint

The current Hust Language License 1.0 allows writing and distributing programs in Hust, but prohibits modifying the Hust toolchain or distributing a modified toolchain. Keep WinHust as an application project. Do not patch the compiler, interpreter, assembler, standard library, or native runtime under the current license. If toolchain changes become essential, first have the Hust copyright holder publish an appropriate license revision or separate written authorization.

## Next implementation steps

1. Complete and test the native Windows x64 compiler and FFI contract under the applicable Hust license.
2. Implement the small Win32 window/event bridge described in `docs/NATIVE_CONTRACT.md`.
3. Implement filesystem enumeration, metadata, file operations, and Recycle Bin integration.
4. Implement WIC image decode, EXIF transforms, scaling, thumbnail cancellation, and a bounded thumbnail cache.
5. Implement Media Foundation playback, seeking, subtitles, and hardware decode fallback.
6. Implement asynchronous media-library scanning with generation cancellation and file-change notifications.
7. Build a portable app that leaves the Windows shell untouched.
8. Add automated Windows integration tests and benchmark against WinRust.
9. Add the installer only after install/uninstall/recovery tests pass.

## Performance rules

- Treat the 2x speed goal as a measured stretch target, not a guaranteed property of Hust.
- Measure median and p95 latency, cold and warm caches, private working set, and idle CPU.
- Avoid polling. Prefer Windows messages, IO completion, file notifications, and media callbacks.
- Bound thumbnail queues and caches. Release decoded images when tabs close.
- Never disable Windows Search or change the active Windows shell in the portable milestone.

## Build status

Blocked pending a complete native Hust compiler and Windows API/media runtime. There is intentionally no fake build script that claims to produce a working executable.
