# WinHust P0 acceptance test plan

A P0 feature is not complete because a window opens. It must pass the behavior, error, lifecycle, and performance checks below.

## Explorer

- Open a drive, known folder, nested folder, UNC path, and Unicode/long path.
- Quick access lists Home, Desktop, Documents, Downloads, Pictures, Music, and Videos when those folders exist.
- This PC lists available drive letters and labels; selecting a known folder or drive navigates inside WinHust.
- The navigation tree tracks the active known folder or containing drive as the address bar changes.
- Inserting or removing a removable drive refreshes the This PC list; removing the active drive returns to Home when available.
- A missing navigation target or stale Back/Forward history entry must not corrupt the current path or either history stack.
- Double-clicking a directory navigates inside WinHust rather than launching a second Explorer window.
- Navigate back, forward, parent, and direct path entry.
- Open multiple tabs and restore the selected tab after closing another.
- Ctrl+Tab, Ctrl+Shift+Tab, Ctrl+PageDown, and Ctrl+PageUp cycle tabs and wrap at either end.
- Verify each tab retains its own location, filter, sort column/direction, layout, selection, focused item, and Back/Forward history.
- Switching tabs restores selected paths and the focused row after the asynchronous directory scan completes.
- Refreshing the same folder preserves still-visible selection; changing folders or filters clears stale selection.
- Verify closing the active, earlier, and final tab selects a valid remaining tab or rejects closing the final tab.
- Opening a new tab with an empty target uses the active tab's current folder.
- Verify new navigation clears only the active tab's Forward history.
- If a destination becomes inaccessible, navigation must report an error without changing the tab's current location or history.
- Sort by name, type, size, and modified date in both directions.
- The active sort column displays an ascending/descending marker and restores the correct marker when switching tabs.
- Sorting preserves every selected path and the focused item, including when row indexes change.
- Hidden files are excluded by default, can be shown with Ctrl+H, and the preference is independent per tab.
- Toggling hidden files starts a new scan and clears selections that may no longer be valid.
- When the primary selected item sorts before another selected item, focus remains on the primary item after every selected row is restored.
- If the previously focused item is no longer selected or no longer exists, selection is preserved without focusing an unrelated row.
- Filter a large directory without blocking input.
- Select one item and multiple items; selection must survive harmless view refreshes.
- If a selection becomes stale after a scan or filter update, open/rename/recycle actions must return a controlled error rather than indexing outside the item list.
- Copy, move, rename, create folder, and cancel an in-progress file operation.
- Properties opens the selected file/folder properties; with no selection it opens the current folder, and multi-selection gives clear guidance rather than opening the wrong item.
- Open With launches the Windows app chooser for exactly one file and rejects folders or multi-selection with a clear message.
- Resolve name collisions without silently overwriting data.
- Delete to the Recycle Bin and restore the item.
- Handle access denied, sharing violations, missing drives, removable media removal, and disk full.
- Verify the UI remains responsive in directories containing at least 100,000 entries.

## Photos

- Open each supported format available on the test PC: JPG, JPEG, JFIF, PNG, BMP, GIF, TIFF, WebP, HEIC, and AVIF.
- Verify EXIF orientations 1 through 8, including mirrored images.
- Verify transparent pixels are composited correctly on the viewer background.
- Verify fit, 100%, cursor-centered wheel zoom, pan, clockwise/counterclockwise rotation, and resize.
- Verify both 90-degree rotation directions preserve every pixel and correctly swap image dimensions.
- Navigate previous/next, first/last, drag-and-drop, and slideshow.
- Left/Right navigate between images while a photo is previewed, skipping non-image files; the same keys seek during video playback.
- A slideshow with fewer than two images must not repeatedly decode the same image and must stop if the gallery shrinks below two items.
- Delete to Recycle Bin, cancel deletion, and handle a file disappearing during decode.
- Start rapid navigation while decoding; an old generation must never replace the current image.
- Delete the final photo while it is loading; late decode callbacks must be invalidated and the old image handle released.
- Fail a decode after navigating; the previous image must not remain attached to the new selection.
- Open a very large image and confirm bounded memory, cancellation, and correct error handling.
- Close the window during a decode; no stale window handle or leaked image buffer may be used.

## Videos

- Open supported MP4, MOV, WMV, AVI, MKV, and WebM samples where Windows codecs permit.
- Verify play, pause, seek, volume, mute, playback speed, fullscreen, and loop.
- Playback controls remain hidden for folders, files, and photos, and appear only when a video is opened or loading.
- Verify playback speed choices update MFPlay and unsupported rates restore the previous selection with a clear message.
- Verify mute toggles audio without changing the volume slider and the status bar reflects the current mute state.
- Failed seek, mute, volume, speed, play/pause, and stop commands remain visible in the status bar until a later successful action.
- Verify restored position is clamped to the media duration and successful playback updates the playing state.
- Verify failed native controls do not update the UI state as if the operation succeeded.
- Verify looping seeks to zero and resumes playback after the end event.
- Verify natural playback completion changes the button back to Play and places the timeline at the end.
- Verify enabling Loop restarts the video after completion and a failed restart leaves a visible error.
- Verify audio and subtitle track selection where exposed by the source.
- Test hardware decode and software fallback.
- Test missing codec, unsupported stream, corrupt file, device removal, and media-session failure.
- Verify asynchronous media-open and play failures leave the loading state and display a useful error.
- Close the window during buffering and verify all media resources are released.
- Verify resume position is saved and restored without writing on every frame.

## Media library and thumbnails

- Add/remove roots, cancel scans, and restart scans.
- Change and clear the search query while scan batches are still arriving; every discovered item must remain available from the unfiltered source collection.
- Deliver batches out of order and verify stale generations are ignored.
- Remove and update files while a query is active; the visible results and source collection must both remain consistent.
- Update/remove files through directory change notifications.
- Creating a file in the active folder triggers a debounced background refresh and the new entry appears without pressing F5.
- A burst of changes is coalesced; switching folders invalidates stale notifications, and closing the window stops and joins the watcher.
- Verify duplicate paths are not inserted.
- Verify thumbnail cache stays within its byte budget.
- Reject replacement or clearing of pinned thumbnails without releasing handles still used by visible items.
- Verify byte-budget arithmetic cannot overflow and unpinned entries are evicted before insertion.
- Verify visible thumbnails remain pinned while off-screen thumbnails are evicted.
- Verify a selected media item is cleared when a query hides it or a library rescan invalidates the selection.
- Verify cache entries are invalidated when file size or modified time changes.

## Safety and shell integration

- P0 portable app must not hide the Windows taskbar, disable Windows Search, or replace Explorer.
- Closing WinHust must leave the Windows desktop unchanged.
- Installer must not run as administrator unless a selected operation requires it.
- Any later shell integration must snapshot original settings and pass install, crash-recovery, and uninstall tests in a VM before release.

## Performance

- Use the protocol in [PERFORMANCE.md](PERFORMANCE.md).
- Publish median, p95, memory, CPU, dataset, and machine details.
- Compare equivalent features and identical test data.
- Do not claim a speedup from language choice alone.
