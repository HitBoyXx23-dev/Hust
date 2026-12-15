# WinHust development handoff

Updated: 2026-12-16

## Current branch

- Repository: https://github.com/HitBoyXx23-dev/Hust
- Branch: `winhust/bootstrap`
- WinRust reference: https://github.com/Lemxy/WinRust
- Keep the Hust `main` branch untouched.

## Current Windows preview

The native Win32 x64 preview is built by GitHub Actions. It currently includes:
- Multiple Explorer tabs, with independent folder, search, media-filter, thumbnail-view, and Back/Forward history state.
- New/Close tab buttons and File menu commands; Ctrl+T and Ctrl+W shortcuts.
- Standard shortcuts: Ctrl+A select all, Ctrl+C/X/V file copy/cut/paste, Ctrl+L address bar, Ctrl+F search, Ctrl+1/2/3 file filters, F2 rename, F5 refresh, F6 slideshow, Delete recycle, Enter open, Backspace Up, and Alt+Left/Right history.
- Browse folders and drives, with Back/Forward/Up navigation and clickable path breadcrumbs.
- Cancellable background folder enumeration, capped at 100,000 visible items.
- A virtualized Windows Details/ListView control with Name, Type, Size, and Date modified columns.
- Column sorting, with directories kept before files.
- Debounced filename search and Photos/Videos filters.
- An optional Photos icon/thumbnail gallery using the Windows Shell thumbnail cache and a bounded 256-image in-memory cache. Thumbnails load asynchronously and failed results are cached to avoid repeated work.
- Multi-selection, Recycle Bin deletion of all selected items, and copying multiple paths as newline-separated text.
- New folder and rename commands, with a modal input prompt and validation for invalid Windows names and reserved device names.
- Copy and Move to folder-picker workflows using Windows Shell progress UI, collision-safe destination renaming, and rejection of recursive self-copy/move targets.
- Native file Cut/Copy/Paste using CF_HDROP and Preferred DropEffect clipboard formats, supporting multi-selection.
- Dark file-list styling and keyboard shortcuts for photo zoom/rotate/slideshow and video playback.
- Asynchronous WIC image decoding with stale-result cancellation and EXIF orientation transforms.
- Photo fit/actual-size, wheel zoom, drag-to-pan, clockwise rotation, slideshow, and EXIF camera/date metadata in the status bar.
- Media Foundation MFPlay video playback in the preview pane with seek, volume, Play/Pause, Stop, and arrow-key controls, subject to installed codecs.
- Context menu for Open, Rename, New folder, Copy to, Move to, Cut, Copy files, Paste, Copy path, and Recycle Bin.

The ListView uses LVS_OWNERDATA, so it requests visible row text on demand instead of inserting up to 100,000 individual listbox strings. Search waits 180 ms after typing before starting a new scan. Folder enumeration and image decoding run off the UI thread. Directory results are capped at 100,000 and decoded images at 512 MiB. The thumbnail cache is capped at 256 images.

CI checks main-window startup, synchronous and asynchronous WIC BMP decoding, virtual ListView creation with a 100,000-item virtual count and four columns, tab-control creation, independent tab state restoration and close behavior, breadcrumb navigation, multi-selection state, folder creation/rename/path-boundary helpers, CF_HDROP clipboard encoding, Shell thumbnail retrieval from a generated BMP, and MFPlay initialization. The seek/volume controls still require real media playback testing with different codecs on a desktop.

This is a temporary C++ Win32 implementation, not yet compiled from Hust. The Hust compiler and Windows FFI remain a separate milestone.

## Build

`.github/workflows/winhust-preview.yml` locates Visual Studio, builds `dist/WinHust.exe`, runs startup/WIC/ListView/Tab/FileOps/Thumbnail/MFPlay smoke checks, and uploads `WinHust-Windows-x64-preview`.

## Next steps

1. Test video seeking and volume against several Windows codecs and improve subtitle/audio track selection.
2. Add thumbnail cache eviction that preserves visible entries and test gallery scrolling on a real desktop.
3. Validate cut/copy/paste behavior with other Windows applications and improve operation cancellation/status.
4. Port tested behavior to Hust once the compiler supports the required Win32 ABI and native interfaces.

## Safety

No shell replacement, startup registration, or Windows Search changes. The app remains portable and runs alongside Windows Explorer.
