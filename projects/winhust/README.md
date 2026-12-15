# WinHust

**A native Windows desktop shell and application suite written in Hust.**

WinHust uses [WinRust](https://github.com/Lemxy/WinRust) as its feature and behavior reference, then implements the applications in Hust rather than shipping Rust binaries. The first release is a normal desktop application that runs alongside Windows Explorer. Replacing the Windows shell is a later, opt-in milestone.

## Applications

- **WinHust Explorer:** tabs, breadcrumbs, navigation, details and thumbnail views, file operations, context menus, drives, Recycle Bin, and archive integration.
- **Hust Photos:** photo library, folder gallery, WIC decoding, EXIF orientation, zoom, pan, rotate, slideshow, metadata, and safe Recycle Bin deletion.
- **Hust Videos:** video library, Media Foundation playback, hardware decoding when available, seek, volume, playback speed, subtitles, and resume position.
- **Hust Search:** fast filename and content search, with NTFS MFT/USN indexing as an optional backend and a normal filesystem fallback.
- **Hust Manager:** process, startup, CPU, memory, GPU, disk, and network views.
- **WinHust Bar:** optional taskbar, Start menu, quick settings, notifications, and window controls.
- **WinHust Settings:** appearance, behavior, accessibility, privacy, updates, and recovery.

## Design principles

1. Native Win32 application. No Electron, browser runtime, Node.js, or .NET dependency.
2. Hust is the application language. Native Windows APIs are exposed through a small, explicit platform layer.
3. Event-driven work. No tight polling loops, no repeated full-directory scans, and no unbounded thumbnail queues.
4. Virtualized lists and bounded caches. Decode only visible or requested media.
5. Safe by default. The first release never disables Windows Search, hides the Windows taskbar, or replaces Explorer.
6. Reversible integration. Any future shell integration records original Windows settings and restores them on uninstall or recovery.
7. Performance claims are benchmarked. Rust is already a native systems language; Hust syntax alone cannot guarantee a speedup.

## Performance targets

WinRust's README reports 60 ms folder opening, 45 ms full-drive search, and 46 MB shell memory on its test system. These are upstream-reported figures, not measurements made by WinHust.

WinHust uses those figures as comparison points. A 2x speed improvement is a stretch target for suitable workloads, not a promise. Every comparison must use the same Windows build, hardware, dataset, build mode, cache state, and feature set. See [PERFORMANCE.md](docs/PERFORMANCE.md).

## Repository layout

- `src/main.hs`: application entry point.
- `src/core/model.hs`: shared application, file, and media models.
- `src/core/thumbnail_cache.hs`: bounded thumbnail cache with visible-item pinning.
- `src/apps/`: Explorer, media library, Photos, and Videos application logic.
- `docs/NATIVE_CONTRACT.md`: native Windows/media services required by the app.
- `docs/PORTING_PLAN.md`: feature mapping and port order.
- `docs/TEST_PLAN.md`: P0 acceptance tests.
- `CONTINUE.md`: handoff notes for the next development session.

## Current status

This is the initial source and architecture scaffold. It is **not yet a working Windows executable**.

The current Hust repository contains a bootstrap interpreter and a source-level compiler pipeline that is not yet self-hosting. The interpreter cannot run this GUI application, and the full native compiler, Win32 FFI, WIC bridge, and Media Foundation bridge are not complete. Do not label a build as working until those pieces compile and the smoke tests pass.

The current Hust license permits programs written in Hust but prohibits modifying or redistributing a modified Hust toolchain. This project therefore keeps application code separate and does not patch the Hust compiler/runtime. Any future toolchain changes need a license update or separate written authorization from the Hust copyright holder.

## WinRust attribution and licensing

WinRust is published by Lemxy under **MIT OR Apache-2.0**. Its implementation is the reference for the feature port. New WinHust code in this folder is original Hust application code. If any WinRust source is translated or adapted, preserve its copyright notices, include the applicable MIT and Apache-2.0 license texts, and identify the changed files. Do not copy third-party plugin code without checking its individual license and notices.

- Upstream: https://github.com/Lemxy/WinRust
- Upstream license files: `LICENSE-MIT` and `LICENSE-APACHE`

## First milestone

Ship a portable WinHust desktop app with a functional file browser, photo gallery/viewer, and video library/player. Keep Windows Explorer and the normal taskbar untouched. Add shell integration only after the portable app has a tested recovery path.
