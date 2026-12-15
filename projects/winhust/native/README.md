# WinHust native preview status

This Windows preview is a native Win32 application prototype. It is **not yet compiled from Hust**.

## Current preview functionality

- Browse folders and drives using the Windows filesystem, with Back/Forward/Up history and cancellable background directory enumeration and image decoding.
- Directory scans return to the UI in batches/results without blocking the window; results are capped at 100,000 per folder to bound memory.
- Filter the current directory to Photos or Videos.
- Search visible filenames.
- Show file sizes in the list.
- Preview supported images using Windows Imaging Component (WIC), fit/actual-size zoom, mouse-wheel zoom, drag-to-pan, and clockwise rotation.
- Play supported videos in the preview pane using Media Foundation (MFPlay), where Windows has a compatible codec; use Playback menu or Space/Escape for play/pause/stop.
- Open unsupported files using the Windows default application.
- Move selected files/folders to the Recycle Bin after confirmation.
- Copy the selected full path to the clipboard.
- Right-click list items for Open, Rename, Properties, Copy path, and Recycle Bin actions. Alt+Enter opens the selected item's Properties; with no selection it opens the current folder.
- Dark basic interface; normal Windows shell is not modified.

## Build and download

The GitHub Actions workflow `.github/workflows/winhust-preview.yml` builds x64 `WinHust.exe`, launches it for a smoke test, and uploads a ZIP artifact named `WinHust-Windows-x64-preview`.

## Known limitations

- This is a proof-of-functionality native bridge written in C++, not the final Hust application.
- The interface is deliberately simple and needs a full UX pass.
- WIC and Media Foundation format support depends on codecs installed on the target Windows machine.
- Directory enumeration is synchronous and can take time in very large folders.
- The media library currently filters one folder at a time; recursive indexing and change notifications are future work.
- No installer, shell replacement, or automatic startup behavior is included.
- No performance comparison with WinRust has been run.

## Next steps

1. Verify asynchronous WIC image preview with EXIF orientation handlings and Media Foundation playback on Windows 10 and 11.
2. Move directory enumeration and thumbnail generation to cancellable workers.
3. Add virtualized details view, tabs, breadcrumbs, file-operation progress, and rename.
4. Add photo zoom/rotate/slideshow and media-library roots.
5. Replace the temporary native prototype with Hust modules once the Hust compiler and Windows FFI can build and link the required native services.
