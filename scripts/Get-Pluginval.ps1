param(
    [string]$OutputDir = "build/tools/pluginval"
)

$ErrorActionPreference = "Stop"

$version = "1.0.4"
$expectedSha256 = "c08e61ce3b96db41636f8ec7e76f4c7e2c13ebdac7fa1b5a1f52b4f32ec715ab"
$downloadUrl = "https://github.com/Tracktion/pluginval/releases/download/v$version/pluginval_Windows.zip"

$repoRoot = Split-Path -Parent $PSScriptRoot
$resolvedOutputDir = if ([System.IO.Path]::IsPathRooted($OutputDir)) {
    $OutputDir
} else {
    Join-Path $repoRoot $OutputDir
}

$archivePath = Join-Path $resolvedOutputDir "pluginval_Windows.zip"
$executablePath = Join-Path $resolvedOutputDir "pluginval.exe"

New-Item -ItemType Directory -Force -Path $resolvedOutputDir | Out-Null

if (-not (Test-Path $archivePath)) {
    Invoke-WebRequest $downloadUrl -OutFile $archivePath
}

$actualSha256 = (Get-FileHash $archivePath -Algorithm SHA256).Hash.ToLowerInvariant()
if ($actualSha256 -ne $expectedSha256) {
    throw "pluginval archive checksum mismatch: expected $expectedSha256, got $actualSha256"
}

if (-not (Test-Path $executablePath)) {
    Expand-Archive $archivePath -DestinationPath $resolvedOutputDir -Force
}

if (-not (Test-Path $executablePath)) {
    throw "pluginval executable was not found after extraction: $executablePath"
}

Write-Output $executablePath
