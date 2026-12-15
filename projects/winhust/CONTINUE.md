# WinHust development handoff

Updated: 2026-12-15

## Current branch

- Repository: https://github.com/HitBoyXx23-dev/Hust
- Branch: `winhust/bootstrap`
- WinRust reference: https://github.com/Lemxy/WinRust
- Keep the Hust `main` branch untouched.

## Current Windows preview

A native Win32 x64 preview builds successfully and passes a startup-window smoke test. The current source adds:
- Folder navigation, filename search, file sizes, and Photos/Videos filters.
- WIC image preview inside the application.
- Media Foundation MFPlay video playback inside the preview pane, subject to installed codecs.
- Recycle Bin deletion with confirmation.
- Copy selected path to clipboard.
- Default-app opening for other file types.

CI now also runs a WIC decode self-test using a generated BMP and an MFPlay player-initialization self-test. These test API initialization, not end-to-end playback of every codec.

The preview remains a temporary C++ Win32 implementation, not a Hust-compiled application. The Hust compiler and Windows FFI are not yet sufficient for the full application.

## Build workflow

`.github/workflows/winhust-preview.yml` locates Visual Studio with vswhere, initializes the x64 toolchain, builds `dist/WinHust.exe`, starts it for a GUI smoke test, runs WIC and MFPlay self-tests, and uploads `WinHust-Windows-x64-preview`.

## Next steps

1. Confirm the new WIC and MFPlay CI self-tests pass.
2. Test actual video playback and image rendering in a real Windows desktop session.
3. Move directory enumeration and image decode off the UI thread with cancellation and bounded memory.
4. Add tabs, breadcrumbs, details view, rename, copy/move progress, photo zoom/rotate/slideshow, and multiple media-library roots.
5. Benchmark against WinRust using identical datasets and machine conditions.
6. Port tested application behavior to Hust when the compiler supports the required Win32 ABI and native interfaces.

## Safety

No shell replacement, startup registration, or Windows Search changes. The app remains portable and runs alongside Windows Explorer.
