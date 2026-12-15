# WinHust native Windows contract

This document defines the platform services required by the Hust application source. It is an interface contract, not a claim that the current Hust runtime already implements these calls.

## 1. Windowing and input

The Win32 host must provide:

- Per-monitor DPI awareness and correct scaling.
- Window creation, destruction, resizing, focus, activation, and z-order.
- A standard Windows message loop.
- Keyboard, mouse, wheel, drag-and-drop, and touch input.
- Menus, dialogs, common controls, clipboard, and notifications.
- Dark-mode title bars and custom drawing without replacing standard accessibility behavior.
- UI Automation names, roles, focus order, and keyboard navigation.
- A watchdog-friendly shutdown path.

Use native Windows messages and event callbacks. Do not poll window state in a loop.

## 2. Filesystem

Required operations:

- Enumerate drives and known folders.
- Enumerate a directory with attributes and metadata.
- Read file size and timestamps without opening file contents.
- Create directory, rename, copy, move, and open files.
- Delete to the Recycle Bin by default.
- Watch a directory for changes.
- Resolve paths and compare them case-insensitively using Windows semantics.
- Report access denied, sharing violation, path-too-long, disk-full, and cancellation distinctly.
- Support long paths and Unicode filenames.

Directory enumeration must be incremental and cancellable. Large directories must not block the UI thread.

## 3. Photo decoding: Windows Imaging Component

The WIC adapter must:

- Initialize COM on every worker thread that uses WIC.
- Decode any image format for which Windows has an installed WIC codec.
- Read EXIF orientation and apply mirror/rotation transforms.
- Normalize output to a documented pixel format such as 32-bit premultiplied BGRA.
- Preserve alpha correctly and composite only when the display surface requires it.
- Scale using a high-quality interpolation mode.
- Return width, height, pixel stride, pixel format, and owned pixel storage.
- Support cancellation and generation IDs.
- Release COM objects and pixel buffers deterministically.

The viewer must not decode every image in a folder. Only the selected image and visible/requested thumbnails are decoded.

## 4. Video playback: Media Foundation

The Media Foundation adapter must:

- Initialize and shut down Media Foundation at the correct process lifecycle boundaries.
- Open a file asynchronously and expose duration, streams, dimensions, frame rate, and codec metadata.
- Play, pause, seek, stop, and close.
- Control volume, mute, and playback rate where supported.
- Select audio and subtitle streams when exposed by the source.
- Use hardware transforms where available and fall back safely to software decoding.
- Report unsupported codec, corrupt file, missing device, and permission errors.
- Release samples and media sessions on close.
- Never spin while waiting for a frame or event.

Format support depends on installed Windows codecs. Do not promise universal MKV/HEVC/AV1 support without verifying the target system.

## 5. Search

- Prefer an optional NTFS MFT/USN backend for indexed local NTFS volumes.
- Validate volume type, permissions, journal availability, and cancellation.
- Fall back to normal directory traversal when the journal is unavailable.
- Do not disable or block the Windows Search service.
- Do not index removable or network drives without user consent.

## 6. Source-level native API surface

The initial Hust modules use the following native service names. These are required implementation targets, not existing APIs in the current Hust bootstrap runtime.

- `native.winhust.app.run`, `open_photos`, `open_videos`
- `native.winhust.fs.enumerate_directory`, `is_directory`, `filter_entries`, `sort_entries`, `image_siblings`, `find_path`, `recycle_delete`, `copy_many`, `move_many`, `rename`, `create_directory`
- `native.winhust.path.canonicalize`, `parent`
- `native.winhust.shell.open_folder`, `open_file`, `confirm_recycle`, `confirm_recycle_many`
- `native.winhust.media.is_image_path`, `is_video_path`, `decode_image_async`, `cancel_image_requests_before`, `release_image`, `zoom_about_cursor`, `rotate_image`
- `native.winhust.media.open_video_async`, `play`, `pause`, `seek`, `set_volume`, `set_muted`, `set_playback_rate`, `select_audio`, `select_subtitle`, `close_video`, `saved_position`, `save_position`, `save_position_throttled`
- `native.winhust.window.invalidate_active`, `schedule_timer`, `cancel_timer`, `set_video_fullscreen`
- `native.winhust.collections.remove_at`, `find_thumbnail`, `find_file_entry`, `find_lru_unpinned_thumbnail`
- `native.winhust.clock.monotonic_ticks`
- `native.winhust.math.min_u64`, `clamp_f64`, `clamp_u32`

Every native call needs an explicit error contract, ownership rule, thread-affinity rule, and cancellation behavior. Handles returned to Hust must have a documented release function.

## 7. Hust compiler/runtime requirements

The WinHust source assumes the documented Hust language direction: structs, enums, generics, optional/result types, ownership, native calls, and concurrency. The current bootstrap interpreter does not implement the full language.

Before a native WinHust build can be claimed, the toolchain must provide a supported way to:

- Compile the required Hust subset to x86-64 PE.
- Link/import Windows APIs and COM interfaces.
- Represent Windows ABI structs and callbacks safely.
- Pass UTF-16 strings and owned buffers across FFI boundaries.
- Receive asynchronous Windows events without polling.
- Run worker threads and cancel work safely.
- Run automated unit and Windows integration tests.

Keep these platform services behind the adapter. Do not spread raw Win32 handles or COM pointers throughout application code.
