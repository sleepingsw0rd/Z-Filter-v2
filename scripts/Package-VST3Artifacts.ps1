param(
    [string]$BuildDir = "build",
    [string]$OutputDir = "dist",
    [string]$Version,
    [string]$SnapshotSha = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot

if (-not $Version) {
    $Version = & (Join-Path $PSScriptRoot "Get-Version.ps1")
}

if ([System.IO.Path]::IsPathRooted($BuildDir)) {
    $resolvedBuildDir = $BuildDir
} else {
    $resolvedBuildDir = Join-Path $repoRoot $BuildDir
}

if ([System.IO.Path]::IsPathRooted($OutputDir)) {
    $resolvedOutputDir = $OutputDir
} else {
    $resolvedOutputDir = Join-Path $repoRoot $OutputDir
}

New-Item -ItemType Directory -Force -Path $resolvedOutputDir | Out-Null

$variants = @(
    @{ Target = "ZFilter2"; Product = "Z-Filter2"; Bundle = "Z-Filter2.vst3" },
    @{ Target = "ZFilterMini2"; Product = "Z-FilterMini2"; Bundle = "Z-FilterMini2.vst3" },
    @{ Target = "ZFilterXL2"; Product = "Z-FilterXL2"; Bundle = "Z-FilterXL2.vst3" }
)

foreach ($variant in $variants) {
    $bundleDir = Join-Path $resolvedBuildDir "$($variant.Target)_artefacts/Release/VST3/$($variant.Bundle)"
    if (-not (Test-Path $bundleDir)) {
        throw "Missing VST3 bundle for $($variant.Product): $bundleDir"
    }

    $suffix = if ($SnapshotSha) { "-$SnapshotSha" } else { "" }
    $archiveName = "$($variant.Product)-$Version$suffix-win-vst3.zip"
    $archivePath = Join-Path $resolvedOutputDir $archiveName

    if (Test-Path $archivePath) {
        Remove-Item $archivePath -Force
    }

    Compress-Archive -Path $bundleDir -DestinationPath $archivePath -CompressionLevel Optimal
}

Write-Host "Packaged VST3 artifacts in $resolvedOutputDir"
