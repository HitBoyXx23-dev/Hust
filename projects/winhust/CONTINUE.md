# WinHust development handoff

Updated: 2026-12-16

## Current branch

- Repository: https://github.com/HitBoyXx23-dev/Hust
- Branch: `winhust/bootstrap`
- WinRust reference: https://github.com/Lemxy/WinRust
- Keep the Hust `main` branch untouched.

## Current Windows preview

The native Win32 x64 preview is built by GitHub Actions. It currently includes:
- Browse folders and drives, with Back/Forward/Up history.
- Cancellable background folder enumeration, capped at 100,000 visible items.
- A virtualized Windows Details/ListView control with Name, Type, Size, and Date modified columns.
- Column sorting, with directories kept before files.
- Debounced filename search and Photos/Videos filters.
- Dark file-list styling and keyboard shortcuts for navigation, open, recycle, photo zoom/rotate/slideshow, and video playback.
- Asynchronous WIC image decoding with stale-result cancellation and EXIF orientation transforms.
- Photo fit/actual-size, wheel zoom, drag-to-pan, clockwise rotation, and slideshow.
- Media Foundation MFPlay video playback in the preview pane, subject to installed codecs.
- Playback menu controls and Space/Escape shortcuts.
- Context menu for Open, Copy path, and Recycle Bin.
- Confirmed Recycle Bin delete and clipboard path copy.

The ListView uses LVS_OWNERDATA, so it requests visible row text on demand instead of inserting up to 100,000 individual listbox strings. Search waits 180 ms after typing before starting a new scan. Folder enumeration and image decoding run off the UI thread. Directory results are capped at 100,000 and decoded images at 512 MiB.

CI checks main-window startup, synchronous and asynchronous WIC BMP decoding, virtual ListView creation with a 100,000-item virtual count and four columns, and MFPlay initialization. It does not test every codec or replace interactive testing on a real desktop.

This is a temporary C++ Win32 implementation, not yet compiled from Hust. The Hust compiler and Windows FFI remain a separate milestone.

## Build

`.github/workflows/winhust-preview.yml` locates Visual Studio, builds `dist/WinHust.exe`, runs startup/WIC/ListView/MFPlay smoke checks, and uploads `WinHust-Windows-x64-preview`.

## Next steps

1. Confirm keyboard handling and dark ListView rendering pass CI.
2. Add proper tabs and breadcrumb navigation.
3. Add safe multi-select file operations, rename, copy/move progress.
4. Add thumbnail caching and image metadata.
5. Test real video playback on Windows 10/11 with different codecs.
6. Port tested behavior to Hust once the compiler supports the required Win32 ABI and native interfaces.

## Safety

No shell replacement, startup registration, or Windows Search changes. The app remains portable and runs alongside Windows Explorer.
