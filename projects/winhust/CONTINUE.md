# WinHust development handoff

Updated: 2026-12-15

## Current branch

- Repository: https://github.com/HitBoyXx23-dev/Hust
- Branch: `winhust/bootstrap`
- Upstream reference: https://github.com/Lemxy/WinRust
- Keep the Hust `main` branch untouched.

## Current Windows preview

A Windows x64 native preview was previously built and passed its startup smoke test. The current source adds:
- Folder navigation, filename search, file sizes, and Photos/Videos filters.
- WIC image preview inside the application.
- Media Foundation MFPlay video playback inside the preview pane, subject to installed codecs.
- Recycle Bin deletion with confirmation.
- Copy selected path to clipboard.
- Default-app opening for other file types.

The updated WIC/MFPlay version is pending its CI build. Do not distribute it until the latest workflow succeeds.

The preview remains a temporary C++ Win32 implementation, not a Hust-compiled application. The Hust compiler and Windows FFI are not yet sufficient for the full application.

## Build workflow

`.github/workflows/winhust-preview.yml` locates Visual Studio with vswhere, initializes the x64 toolchain, builds `dist/WinHust.exe`, starts it for a smoke test, and uploads `WinHust-Windows-x64-preview`.

## Next steps

1. Fix any C++/Windows SDK errors surfaced by CI.
2. Test image decode and video playback in a real Windows desktop session.
3. Add asynchronous folder enumeration and image decode, cancellation, and bounded thumbnail memory.
4. Add tabs, breadcrumbs, details view, rename/copy/move progress, photo zoom/rotate/slideshow, and multiple media-library roots.
5. Benchmark against WinRust on identical Windows machines and datasets.
6. Port tested application behavior to Hust when the compiler supports the required Win32 ABI and native interfaces.

## Safety

No shell replacement, startup registration, or Windows Search changes. The app remains portable and runs alongside Windows Explorer.
