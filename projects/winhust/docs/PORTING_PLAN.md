# WinRust to WinHust porting plan

## Porting strategy

WinRust is a feature and behavior reference. WinHust is a separate implementation in Hust. Do not run a blind whole-repository text conversion and call the output a port.

The Hust `--convert-rust-dir` command is a source translator. It does not type-check, resolve traits, expand arbitrary macros, or compile the resulting files. Use it only to accelerate mechanical translation, then manually redesign each module around Hust's APIs and validate every translated construct.

## Upstream component map

| WinRust component | WinHust destination | Priority |
|---|---|---:|
| `plugins/rust-explorer` | `src/apps/explorer` | P0 |
| `plugins/photoview` | `src/apps/photos` | P0 |
| `plugins/wintools/src/player.rs` | `src/apps/videos` | P0 |
| `common/src/files.rs` | `src/core/files` | P0 |
| `plugins/rust-search` | `src/apps/search` | P1 |
| `plugins/rtaskmgr-win32` | `src/apps/manager` | P1 |
| `plugins/rs-du` | `src/apps/disk` | P1 |
| `plugins/topbar` | `src/shell/bar` | P2 |
| `ReShell` | `src/shell/integration` | P2 |
| installer and restore modules | `src/install` | P2 |

## P0: portable desktop application

### Explorer

- Drives and known folders.
- Breadcrumb navigation, back/forward history, tabs.
- Details, tiles, and thumbnail views.
- Sort by name, type, size, and modified date.
- Multi-select, copy, move, rename, create folder, delete to Recycle Bin.
- File properties and context menu.
- Virtualized rows and asynchronous directory loading.
- File operation progress, cancellation, and collision handling.

### Photos

- JPG, JPEG, JFIF, PNG, BMP, GIF, TIFF, WebP, HEIC, and AVIF when a Windows codec is installed.
- WIC decode to a consistent BGRA surface.
- Apply EXIF orientation before display.
- Composite transparent pixels against the viewer background.
- Previous/next image from the current folder, sorted case-insensitively.
- Fit, 100%, cursor-centered zoom, drag-to-pan, rotate, and slideshow.
- Asynchronous decode with generation IDs so an old decode cannot overwrite a newer selection.
- Bounded decoded-image cache. Decode only the current image and requested thumbnails.
- Delete uses the Windows Recycle Bin, never permanent deletion by default.

### Videos

- MP4, MOV, WMV, AVI, MKV, WebM, and other formats only when the installed Media Foundation codecs support them.
- Media Foundation source reader/player backend.
- Hardware decoding where supported, with software fallback.
- Play/pause, timeline seeking, volume, mute, playback speed, fullscreen.
- Subtitle track selection where the source and Windows decoder expose it.
- Resume position stored per user and per file.
- Playback errors explain missing codecs and unsupported streams.
- No bundled FFmpeg in the initial build. A separately licensed optional backend can be evaluated later.

## P1: productivity tools

- Filename search with incremental results.
- NTFS MFT/USN index as an optional fast backend, with access checks and filesystem fallback.
- Process and startup manager.
- CPU, RAM, GPU, disk, and network telemetry.
- Disk space analysis and a cleanup preview.
- Destructive cleanup requires explicit confirmation and never deletes personal files by default.

## P2: shell integration

- Custom taskbar and Start menu.
- Optional hotkeys and quick settings.
- Optional Explorer shell replacement.
- Record every changed registry/service/task setting before mutation.
- Restore exact original values and running states on uninstall.
- Watchdog restores the stock shell if the replacement crashes.
- Recovery instructions must work from Ctrl+Alt+Del and Task Manager.
- No irreversible debloat or purge actions in the default installer.

## Native platform layer

Keep OS-specific work behind small interfaces:

- `platform/win32`: windows, messages, menus, DPI, clipboard, shell integration.
- `platform/fs`: directory enumeration, metadata, file operations, notifications, Recycle Bin.
- `platform/wic`: image decode, EXIF metadata, transforms, scaling.
- `platform/mf`: video sessions, decode, audio, subtitles, device events.
- `platform/search`: MFT/USN and fallback traversal.
- `platform/perf`: process, system, GPU, disk, and network metrics.

The native API contract is documented in `NATIVE_CONTRACT.md`.

## Licensing

WinRust's repository declares MIT OR Apache-2.0. Preserve upstream copyright notices and include both license texts in any distribution that contains translated or adapted WinRust source. Mark each modified/translated source file. Check individual third-party dependencies and plugin licenses before copying or translating their code. New WinHust application code must not be represented as original WinRust code.
