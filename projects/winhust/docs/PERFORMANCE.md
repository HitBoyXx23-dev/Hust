# WinHust performance plan

## Baseline

WinRust's upstream README reports these measurements on its test system:

| Operation | WinRust-reported result |
|---|---:|
| Open a folder | 60 ms |
| Search whole C: drive | 45 ms |
| Shell memory | 46 MB |

These numbers have not been independently reproduced here. They are reference points, not guaranteed results for another machine or Windows build.

## Goals

A 2x speed improvement means completing a comparable operation in half the time. That is an ambitious stretch target. Rust already compiles to native machine code, so changing syntax to Hust does not automatically make the program twice as fast.

| Metric | Initial target |
|---|---|
| Folder open | At or below WinRust median; 2x faster is a stretch goal |
| Search | At or below WinRust median; 2x faster is a stretch goal |
| Idle CPU | Near 0% average with no active work |
| Idle memory | At least 25% below the measured WinRust baseline, if feature parity permits |
| Startup | At or below WinRust median |
| Thumbnail memory | Bounded by a configurable cache budget |
| Video playback | Smooth playback without busy polling; use hardware decode when available |

## Benchmark protocol

1. Use the same physical PC, Windows build, power plan, display scaling, and storage device.
2. Build both applications in optimized release mode.
3. Use identical folder trees, file counts, file sizes, and media assets.
4. Measure cold-cache and warm-cache runs separately.
5. Run at least 30 trials per operation and report median, p95, minimum, and maximum.
6. Measure private working set and CPU over a five-minute idle period after startup.
7. Record search scope, NTFS volume type, index state, access permissions, and whether the Windows Search service is running.
8. Compare equivalent features. A faster result that omits work is not a valid win.
9. Publish raw CSV results with the WinHust build hash and test machine details.

## Performance engineering rules

- Use native x64 release code, link-time optimization when supported, and strip symbols only in release artifacts.
- Keep the UI thread responsive. Move filesystem enumeration, image decoding, and metadata reads to bounded workers.
- Use generation IDs and cancellation so stale media work is discarded.
- Use virtualized lists. Do not instantiate one UI element per file in a large directory.
- Use Windows file notifications to refresh changed views instead of polling.
- Cache metadata and thumbnails with explicit size limits and eviction.
- Avoid decoding full-resolution images for thumbnail tiles.
- Use WIC high-quality scaling and Media Foundation hardware decoding where available.
- Avoid unnecessary copies of pixel buffers and large file data.
- Keep the portable app independent of shell-wide registry/service changes.

## Reporting

Never say "WinHust is 2x faster than Rust" based on language choice. Report the measured comparison against WinRust, on a named test configuration, with the test method and raw results.
