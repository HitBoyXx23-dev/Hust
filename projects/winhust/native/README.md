# WinHust native preview

The current Windows x64 preview is a native Win32 application prototype written in C++. It is **not yet compiled from Hust**. The Hust application modules are developed alongside the preview, with static source-invariant checks in CI.

## Current functionality

### Explorer

- Multiple tabs with independent folder, filter, search, hidden-item visibility, sort column/direction, selection, focused item, and Back/Forward history. Ctrl+Tab/Shift+Tab and Ctrl+PageUp/PageDown cycle tabs.
- Drive and folder browsing, address-bar navigation, clickable breadcrumbs, and cancellable background enumeration.
- A native TreeView sidebar with Quick access known folders and This PC drive roots, including device-arrival/removal refresh.
- Active-folder change notifications refresh the virtual list after a short debounce; stale events are ignored and the watcher is stopped cleanly on navigation/shutdown.
- Virtualized Details/ListView with Name, Type, Size, and Date modified columns; up to 100,000 visible entries per folder.
- Debounced filename search and Files, Photos, and Videos filters.
- Hidden files are hidden by default; Ctrl+H toggles visibility independently per tab.
- Column sorting preserves selected paths and keyboard focus and displays an ascending/descending header marker. Tab switching restores sort, selection, and focus after the asynchronous scan.
- New folder, rename, Properties (Alt+Enter), Recycle Bin deletion, copy/move to folder, and native Cut/Copy/Paste.
- Context menu for Open, Open with, Rename, Properties, New folder, Copy to, Move to, Cut, Copy files, Paste, Copy path, and Recycle Bin. Open With invokes the Windows app chooser for a single file.
- Shell progress UI for copy/move, collision-safe destination naming, and protection against recursive self-copy/move.
- Native clipboard data uses CF_HDROP and Preferred DropEffect for multi-item file copy/cut/paste.

### Photos

- Asynchronous Windows Imaging Component (WIC) decoding with generation-based stale-result cancellation.
- EXIF orientation transforms and camera/date metadata where available.
- Fit, actual-size, wheel zoom, drag-to-pan, clockwise/counterclockwise rotation, and Left/Right previous/next photo navigation.
- Optional thumbnail gallery backed by Windows Shell thumbnails and a bounded 256-image LRU cache.
- Slideshow with safe handling for galleries containing fewer than two images.

### Videos

- Media Foundation MFPlay preview, subject to codecs installed on Windows.
- Play/Pause, Stop, seeking, volume, mute, 0.5x–2x playback speed, and optional looping.
- Natural playback completion updates the player state; failed media/control operations are reported in the status bar.
- Playback controls are hidden outside video preview.

## Build and download

The [WinHust native preview workflow](https://github.com/HitBoyXx23-dev/Hust/actions/workflows/winhust-preview.yml) builds the x64 executable and packages it with `CONTINUE.md`.

Latest successful build: [GitHub Actions run 49618248493](https://github.com/HitBoyXx23-dev/Hust/actions/runs/49618248493)

Download: [WinHust Windows x64 preview artifact](https://github.com/HitBoyXx23-dev/Hust/actions/runs/49618248493/artifacts/16916682200)

## CI coverage

The workflow builds the native executable, checks Hust source invariants, and runs smoke tests for startup, WIC synchronous/asynchronous decoding, virtual ListView behavior, tab state, per-tab sort/selection/focus/hidden-item preferences, file operations and Properties target resolution, Shell thumbnails, photo transforms/navigation, playback controls, and MFPlay initialization.

These tests verify the native preview and selected source invariants. They do **not** compile or type-check the Hust application modules. End-to-end codec compatibility and real-media playback still need testing on Windows 10/11 desktops.

## Known limitations

- The current executable is a temporary C++ Win32 implementation, not the final Hust application.
- WIC and Media Foundation format support depends on codecs installed on the target Windows machine.
- No installer, shell replacement, or automatic startup behavior is included.
- No performance comparison with WinRust has been run. See [PERFORMANCE.md](../docs/PERFORMANCE.md) before making performance claims.
- Native Hust compiler, Windows ABI/FFI, COM callbacks, and platform adapters remain separate milestones.

## Next steps

1. Test thumbnail gallery scrolling and real video playback, seeking, mute, speed, and looping on Windows 10/11.
2. Connect the Hust Explorer workspace/tab model to the native window host.
3. Implement and test the platform adapters declared in [NATIVE_CONTRACT.md](../docs/NATIVE_CONTRACT.md).
4. Add executable Hust state tests and a real compiler/type-check step when the toolchain supports the required language subset.

See [CONTINUE.md](../CONTINUE.md) for the full development handoff and [TEST_PLAN.md](../docs/TEST_PLAN.md) for acceptance criteria.
