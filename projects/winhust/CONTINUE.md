# WinHust development handoff

Updated: 2026-12-15

## Branch and upstream

- Repository: https://github.com/HitBoyXx23-dev/Hust
- Branch: `winhust/bootstrap`
- WinRust reference: https://github.com/Lemxy/WinRust
- Keep the Hust `main` branch untouched while WinHust is developed on this branch.

## Working executable

A Windows x64 native preview build now exists. The current CI artifact is produced by `.github/workflows/winhust-preview.yml` and is named `WinHust-Windows-x64-preview`. It passes an automated process/window startup smoke test.

The preview is a C++ Win32 bridge, **not a Hust-compiled binary**. Do not represent it as a completed Hust application.

## Preview capabilities

- Browse local folders.
- Filter current folder to Photos or Videos.
- Search filenames in the current folder.
- Display file sizes.
- Preview images through WIC.
- Play videos in the preview pane through Media Foundation MFPlay, subject to installed Windows codecs.
- Open other files with the registered Windows application.
- Recycle Bin delete with confirmation.
- Copy full selected path.

## Important technical boundary

The Hust Rust-to-Hust translator produced files but did not create compilable Hust application source. It reported thousands of constructs that remain untranslated. The current Hust compiler/FFI path is not yet sufficient for this GUI.

The temporary native preview is therefore a practical stepping stone for testing the Windows UX and native API choices. It must later be replaced by Hust application modules when the compiler supports the required Windows ABI and native APIs.

## Next work

1. Confirm the WIC/MFPlay preview builds and passes smoke tests.
2. Add UI interaction tests for browsing, filtering, image preview, video playback, and Recycle Bin deletion.
3. Move enumeration, WIC decode, and thumbnail generation off the UI thread with cancellation and bounded memory.
4. Add tabs, breadcrumbs, details view, rename, copy/move progress, photo zoom/rotate/slideshow, and media library roots.
5. Benchmark against WinRust using identical datasets and machine conditions.
6. Migrate the tested native behavior to Hust after native compiler/FFI support is ready.

## Safety

No shell replacement, startup registration, or Windows Search changes. Keep this as a portable app. Do not promise codec support beyond what Windows reports on the target machine.
