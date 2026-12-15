# WinHust development handoff

Updated: 2026-12-15

## Current branch

- Repository: https://github.com/HitBoyXx23-dev/Hust
- Branch: `winhust/bootstrap`
- WinRust reference: https://github.com/Lemxy/WinRust
- Keep the Hust `main` branch untouched.

## Current Windows preview

The native Win32 x64 preview has passed CI for startup, WIC BMP decoding, and MFPlay initialization. Current functionality:
- Browse folders and drives, with Back/Forward/Up history.
- Cancellable background folder enumeration, capped at 100,000 visible items.
- Filename search, Photos/Videos filters, directories-first sorting, and file sizes.
- Asynchronous WIC image decoding with stale-result cancellation and EXIF orientation transforms.
- Photo fit/actual-size, wheel zoom, drag-to-pan, clockwise rotation, and slideshow.
- Media Foundation MFPlay video playback in the preview pane, subject to codecs.
- Playback menu controls and Space/Escape shortcuts.
- Context menu for Open, Copy path, and Recycle Bin.
- Confirmed Recycle Bin delete and clipboard path copy.

Folder enumeration and image decoding run off the UI thread. Generation IDs cancel obsolete work when the user navigates or selects another image. Directory results are capped at 100,000 and decoded images at 512 MiB.

CI checks main-window startup, synchronous WIC BMP decode, asynchronous WIC BMP decode, and MFPlay initialization. It does not test every EXIF orientation or media codec and does not replace interactive testing on a real desktop.

This is a temporary C++ Win32 implementation, not a Hust-compiled application. The Hust compiler and Windows FFI remain insufficient for the complete native application.

## Build

`.github/workflows/winhust-preview.yml` locates Visual Studio, builds `dist/WinHust.exe`, runs startup/WIC/MFPlay smoke checks, and uploads `WinHust-Windows-x64-preview`.

## Next steps

1. Confirm the slideshow and async WIC self-test pass CI.
2. Add EXIF-oriented fixtures and thumbnail caching.
3. Add tabs, breadcrumbs, details view, rename, and copy/move progress.
4. Test real video playback and image rendering on Windows 10/11 with different codecs.
5. Benchmark against WinRust on identical hardware and datasets.
6. Port tested behavior to Hust once the compiler supports the required Win32 ABI and native interfaces.

## Safety

No shell replacement, startup registration, or Windows Search changes. The app remains portable and runs alongside Windows Explorer.
