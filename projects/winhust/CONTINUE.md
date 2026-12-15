# WinHust development handoff

Updated: 2026-12-16

## Latest native preview reliability pass
The active folder now uses a blocking Windows change-notification worker with a stop event, generation-checked UI messages, and a 250 ms debounce. Create/rename/size/write/attribute changes automatically trigger a rescan. The watcher is stopped and joined before navigation or window shutdown, and CI verifies a real file created after the initial scan appears without pressing Refresh.

The playback and search debounce timers now use distinct IDs, with a compile-time assertion preventing a future collision. Common-controls initialization now explicitly includes trackbars, and CI creates both playback sliders and verifies their ranges. MFPlay asynchronous failures from media creation, setting the media item, or starting playback are sent back to the UI and produce a clear error instead of leaving the player stuck in a loading state.

## Latest source correctness pass

The Hust application modules now retain an unfiltered media-library collection so changing search queries does not discard scan results. Scan batches deduplicate against that source collection, and file updates/removals update it before the visible query is reapplied. Thumbnail cache replacement and clearing now protect pinned image handles, and budget checks avoid unsigned addition overflow. Photos invalidate late decode callbacks and release stale image handles when navigating, failing, or emptying the gallery. Video state is committed only after native controls succeed, restored positions are clamped, media-ready updates the playing state, and looping restarts playback. Media-library selection is cleared when hidden by a query or invalidated by a rescan. Photo slideshows stop when fewer than two images remain. Explorer folder activation now navigates within the app. The Hust Explorer model now has an explicit workspace/tab structure, per-tab navigation histories, validated tab creation/switch/close operations, and refresh preserves the active filename filter. Explorer item actions now share a bounds-checked selected-index helper so stale selections return a controlled error instead of indexing an invalid row. Opening a tab without an explicit target defaults to the current tab's folder. Destination scans now complete before navigation/history state is committed, so an inaccessible destination cannot leave a tab pointing at a folder whose contents were never loaded. Refresh, navigation, filtering, and sorting now request a redraw after successful state changes. Sorting preserves every selected path by path, then restores the primary focused row in a separate pass so later selected rows cannot clear keyboard focus. Native tabs now save and restore their own sort state, selection, and focused item after asynchronous scans.

A PowerShell static source-invariant check runs in CI. It is a regression guard only, not a Hust compiler/type-check; the native preview remains C++ until the Hust compiler and Windows FFI can build the application.

## Current branch

- Repository: https://github.com/HitBoyXx23-dev/Hust
- Branch: `winhust/bootstrap`
- WinRust reference: https://github.com/Lemxy/WinRust
- Keep the Hust `main` branch untouched.

## Current Windows preview

The native Win32 x64 preview is built by GitHub Actions. The current UI includes a Quick access and This PC sidebar populated from Windows Known Folders and available drives. Latest successful run: https://github.com/HitBoyXx23-dev/Hust/actions/runs/49619954021

Latest downloadable artifact: https://github.com/HitBoyXx23-dev/Hust/actions/runs/49619954021/artifacts/16918570550

It currently includes:
- Multiple Explorer tabs, with independent folder, search, media-filter, thumbnail-view, hidden-item visibility, sort column/direction, selected paths, focused item, and Back/Forward history state.
- New/Close tab buttons and File menu commands; Ctrl+T and Ctrl+W shortcuts.
- Standard shortcuts: Ctrl+A select all, Ctrl+C/X/V file copy/cut/paste, Ctrl+H show hidden items, Ctrl+Tab/Shift+Tab and Ctrl+PageUp/PageDown switch tabs, Ctrl+L address bar, Ctrl+F search, Ctrl+1/2/3 file filters, F2 rename, F5 refresh, F6 slideshow, Delete recycle, Enter open, Alt+Enter Properties, Backspace Up, and Alt+Left/Right history.
- Browse folders and drives, with Back/Forward/Up navigation and clickable path breadcrumbs.
- Left navigation tree with Quick access (Home, Desktop, Documents, Downloads, Pictures, Music, Videos) and This PC drive list; selection follows the current known folder or containing drive.
- Drive nodes refresh on Windows device-arrival/removal notifications. Missing destinations and stale history entries are rejected without corrupting navigation history.
- The active folder is monitored with FindFirstChangeNotification; file create/rename/size/write/attribute changes are coalesced with a 250 ms debounce and trigger a background rescan. The watcher uses a stop event, generation checks, and a joined worker thread.
- Cancellable background folder enumeration, capped at 100,000 visible items.
- A virtualized Windows Details/ListView control with Name, Type, Size, and Date modified columns.
- Column sorting, with directories kept before files, multi-selection restored by path, and a visible active-column direction marker.
- Debounced filename search and Photos/Videos filters.
- An optional Photos icon/thumbnail gallery using the Windows Shell thumbnail cache and a bounded 256-image LRU cache. Thumbnails load asynchronously and failed results are cached to avoid repeated work.
- Multi-selection, Recycle Bin deletion of all selected items, and copying multiple paths as newline-separated text.
- New folder and rename commands, with a modal input prompt and validation for invalid Windows names and reserved device names.
- Copy and Move to folder-picker workflows using Windows Shell progress UI, collision-safe destination renaming, and rejection of recursive self-copy/move targets.
- Native file Cut/Copy/Paste using CF_HDROP and Preferred DropEffect clipboard formats, supporting multi-selection.
- Dark file-list styling and keyboard shortcuts for photo zoom/rotate/slideshow and video playback.
- Asynchronous WIC image decoding with stale-result cancellation and EXIF orientation transforms.
- Photo fit/actual-size, wheel zoom, drag-to-pan, clockwise and counterclockwise rotation, Left/Right previous/next image navigation, slideshow, and EXIF camera/date metadata in the status bar.
- Media Foundation MFPlay video playback in the preview pane with seek, volume, Play/Pause, Stop, selectable playback speed, mute toggle, optional loop playback, and arrow-key controls, subject to installed codecs.
- Context menu for Open, Open with, Rename, Properties, New folder, Copy to, Move to, Cut, Copy files, Paste, Copy path, and Recycle Bin. Alt+Enter opens Properties for one selected item or the current folder.

The ListView uses LVS_OWNERDATA, so it requests visible row text on demand instead of inserting up to 100,000 individual listbox strings. Search waits 180 ms after typing before starting a new scan. Folder enumeration and image decoding run off the UI thread. Directory results are capped at 100,000 and decoded images at 512 MiB. The thumbnail cache is capped at 256 images and evicts least-recently-used entries.

CI checks main-window startup, Quick access/This PC tree construction and selection mapping, safe invalid-path/history handling, a real temp-folder change notification and automatic refresh, synchronous and asynchronous WIC BMP decoding, virtual ListView creation with a 100,000-item virtual count and four columns, tab-control creation, independent tab state restoration and close behavior, breadcrumb navigation, multi-selection state, folder creation/rename/path-boundary helpers, CF_HDROP clipboard encoding, Shell thumbnail retrieval from a generated BMP, playback trackbar creation/ranges, and MFPlay initialization. The seek/volume controls are created and range-tested in CI; media-open failures are surfaced instead of leaving the preview stuck. End-to-end playback, seeking, and codec compatibility still require real media testing on a desktop.

This is a temporary C++ Win32 implementation, not yet compiled from Hust. The latest navigation-tree smoke test and all existing CI checks pass. The Hust compiler and Windows FFI remain a separate milestone.

## Build

`.github/workflows/winhust-preview.yml` locates Visual Studio, builds `dist/WinHust.exe`, runs startup/WIC/ListView/Tab/FileOps/Thumbnail/MFPlay smoke checks, and uploads `WinHust-Windows-x64-preview`.

## Next steps

1. Test thumbnail gallery scrolling and video playback on a real Windows desktop.
   - Explorer sort restoration now reapplies selected state first and focused state last; CI tests both retained and missing primary-focus paths.
2. Connect the Hust workspace/tab model to the native window host and add executable state tests.
   - Quick access/This PC navigation tree is now present, follows the active location, and refreshes on device arrival/removal.
3. Implement and test the native platform adapters declared in NATIVE_CONTRACT.md.
4. Add a real Hust compiler/type-check step for these source modules when the toolchain supports the required language subset.

## Safety

No shell replacement, startup registration, or Windows Search changes. The app remains portable and runs alongside Windows Explorer.
