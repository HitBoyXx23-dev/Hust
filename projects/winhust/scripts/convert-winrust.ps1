param(
    [Parameter(Mandatory = $true)][string]$UpstreamPath,
    [Parameter(Mandatory = $true)][string]$OutputPath
)

$ErrorActionPreference = "Stop"
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..\..")).Path
$Converter = Join-Path $RepoRoot "bin\HustInterpreter.exe"
$UpstreamRoot = (Resolve-Path $UpstreamPath).Path
$OutputRoot = [System.IO.Path]::GetFullPath($OutputPath)

if (-not (Test-Path $Converter -PathType Leaf)) {
    throw "Hust converter not found: $Converter"
}
if (-not (Test-Path (Join-Path $UpstreamRoot "Cargo.toml") -PathType Leaf)) {
    throw "The selected upstream path is not a WinRust checkout: $UpstreamRoot"
}

New-Item -ItemType Directory -Force -Path $OutputRoot | Out-Null
$LogPath = Join-Path $OutputRoot "conversion.log"
$Modules = @(
    "plugins/rust-explorer/src",
    "plugins/photoview/src",
    "plugins/wintools/src",
    "common/src",
    "plugins/rust-search/src",
    "plugins/rtaskmgr-win32/src",
    "plugins/topbar/src",
    "ReShell/src"
)

"WinHust Rust-to-Hust conversion audit" | Set-Content -Path $LogPath
"Upstream: $UpstreamRoot" | Add-Content -Path $LogPath
"Converter: $Converter" | Add-Content -Path $LogPath

foreach ($Module in $Modules) {
    $Source = Join-Path $UpstreamRoot ($Module.Replace("/", "\"))
    if (-not (Test-Path $Source -PathType Container)) {
        "SKIP missing module: $Module" | Tee-Object -FilePath $LogPath -Append
        continue
    }

    $Name = $Module.Replace("/", "_")
    $Destination = Join-Path $OutputRoot $Name
    New-Item -ItemType Directory -Force -Path $Destination | Out-Null
    "CONVERT $Module -> $Name" | Tee-Object -FilePath $LogPath -Append

    $Output = & $Converter --convert-rust-dir $Source $Destination 2>&1
    $ExitCode = $LASTEXITCODE
    $Output | Tee-Object -FilePath $LogPath -Append
    if ($ExitCode -ne 0) {
        throw "Conversion failed for $Module with exit code $ExitCode"
    }
}

$UpstreamCommit = (& git -C $UpstreamRoot rev-parse HEAD).Trim()
$UpstreamCommit | Set-Content (Join-Path $OutputRoot "UPSTREAM_COMMIT.txt")
Copy-Item (Join-Path $UpstreamRoot "LICENSE-MIT") $OutputRoot
Copy-Item (Join-Path $UpstreamRoot "LICENSE-APACHE") $OutputRoot

$ConvertedFiles = @(Get-ChildItem -Path $OutputRoot -Recurse -File -Filter "*.hs").Count
@"
# WinHust conversion audit

- Upstream repository: https://github.com/Lemxy/WinRust
- Upstream commit: $UpstreamCommit
- Converted Hust source files: $ConvertedFiles
- Converter: the checked-in HustInterpreter.exe Rust-to-Hust source translator

This output is a translation baseline only. The converter does not type-check,
resolve Rust traits, expand arbitrary macros, or compile the result. Review
conversion.log and every generated .hs file before using any translated code.
The upstream MIT and Apache-2.0 license texts are included for review.
"@ | Set-Content (Join-Path $OutputRoot "PORTING_REPORT.md")

Write-Host "Converted $ConvertedFiles Rust source files into the audit output."
Write-Host "This is not a compiled WinHust build."
