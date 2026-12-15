# WinHust P0 acceptance test plan

A P0 feature is not complete because a window opens. It must pass the behavior, error, lifecycle, and performance checks below.

## Explorer

- Open a drive, known folder, nested folder, UNC path, and Unicode/long path.
- Navigate back, forward, parent, and direct path entry.
- Open multiple tabs and restore the selected tab after closing another.
- Sort by name, type, size, and modified date in both directions.
- Filter a large directory without blocking input.
- Select one item and multiple items; selection must survive harmless view refreshes.
- Copy, move, rename, create folder, and cancel an in-progress file operation.
- Resolve name collisions without silently overwriting data.
- Delete to the Recycle Bin and restore the item.
- Handle access denied, sharing violations, missing drives, removable media removal, and disk full.
- Verify the UI remains responsive in directories containing at least 100,000 entries.

## Photos

- Open each supported format available on the test PC: JPG, JPEG, JFIF, PNG, BMP, GIF, TIFF, WebP, HEIC, and AVIF.
- Verify EXIF orientations 1 through 8, including mirrored images.
- Verify transparent pixels are composited correctly on the viewer background.
- Verify fit, 100%, cursor-centered wheel zoom, pan, clockwise/counterclockwise rotation, and resize.
- Navigate previous/next, first/last, drag-and-drop, and slideshow.
- Delete to Recycle Bin, cancel deletion, and handle a file disappearing during decode.
- Start rapid navigation while decoding; an old generation must never replace the current image.
- Open a very large image and confirm bounded memory, cancellation, and correct error handling.
- Close the window during a decode; no stale window handle or leaked image buffer may be used.

## Videos

- Open supported MP4, MOV, WMV, AVI, MKV, and WebM samples where Windows codecs permit.
- Verify play, pause, seek, volume, mute, playback speed, fullscreen, and loop.
- Verify audio and subtitle track selection where exposed by the source.
- Test hardware decode and software fallback.
- Test missing codec, unsupported stream, corrupt file, device removal, and media-session failure.
- Close the window during buffering and verify all media resources are released.
- Verify resume position is saved and restored without writing on every frame.

## Media library and thumbnails

- Add/remove roots, cancel scans, and restart scans.
- Deliver batches out of order and verify stale generations are ignored.
- Update/remove files through directory change notifications.
- Verify duplicate paths are not inserted.
- Verify thumbnail cache stays within its byte budget.
- Verify visible thumbnails remain pinned while off-screen thumbnails are evicted.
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
