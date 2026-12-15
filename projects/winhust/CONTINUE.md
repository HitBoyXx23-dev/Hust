# WinHust development handoff

Updated: 2026-12-15

## Current branch

- Repository: https://github.com/HitBoyXx23-dev/Hust
- Branch: `winhust/bootstrap`
- WinRust reference: https://github.com/Lemxy/WinRust
- Keep the Hust `main` branch untouched.

## Current Windows preview

A native Win32 x64 preview builds and passes its CI checks:
- Folder navigation, filename search, file sizes, and Photos/Videos filters.
- WIC image preview inside the application.
- Image fit, actual-size scaling, mouse-wheel zoom, drag-to-pan, and clockwise rotation.
- Media Foundation MFPlay video playback inside the preview pane, subject to installed codecs.
- Playback menu and Space/Escape play/pause/stop shortcuts.
- Recycle Bin deletion with confirmation.
- Copy selected path to clipboard.
- Default-app opening for other file types.

CI checks:
1. Launch the main GUI and verify a main window exists.
2. Generate a BMP fixture and verify WIC can decode it.
3. Initialize MFPlay using a hidden window.

These checks prove the preview builds and the core Windows APIs initialize. They do not prove playback for every media codec or replace real desktop testing.

The preview remains a temporary C++ Win32 implementation, not a Hust-compiled application. The Hust compiler and Windows FFI are not yet sufficient for the full application.

## Build workflow

`.github/workflows/winhust-preview.yml` locates Visual Studio with vswhere, initializes the x64 toolchain, builds `dist/WinHust.exe`, runs the three smoke checks, and uploads `WinHust-Windows-x64-preview`.

## Next steps

1. Run CI after each source update and fix all compile/test regressions.
2. Test actual video playback and image rendering in a real Windows desktop session.
3. Move directory enumeration and image decode off the UI thread with cancellation and bounded memory.
4. Add tabs, breadcrumbs, details view, rename, copy/move progress, slideshow, and multiple media-library roots.
5. Benchmark against WinRust using identical datasets and machine conditions.
6. Port tested application behavior to Hust when the compiler supports the required Win32 ABI and native interfaces.

## Safety

No shell replacement, startup registration, or Windows Search changes. The app remains portable and runs alongside Windows Explorer.
