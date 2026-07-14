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

$resolvedBuildDir = if ([System.IO.Path]::IsPathRooted($BuildDir)) {
    $BuildDir
} else {
    Join-Path $repoRoot $BuildDir
}

$resolvedOutputDir = if ([System.IO.Path]::IsPathRooted($OutputDir)) {
    $OutputDir
} else {
    Join-Path $repoRoot $OutputDir
}

& (Join-Path $PSScriptRoot "Package-VST3Artifacts.ps1") `
    -BuildDir $resolvedBuildDir `
    -OutputDir $resolvedOutputDir `
    -Version $Version `
    -SnapshotSha $SnapshotSha

$variants = @(
    @{ Target = "ZFilter2"; Product = "Z-Filter2"; Executable = "Z-Filter2.exe" },
    @{ Target = "ZFilterMini2"; Product = "Z-FilterMini2"; Executable = "Z-FilterMini2.exe" },
    @{ Target = "ZFilterXL2"; Product = "Z-FilterXL2"; Executable = "Z-FilterXL2.exe" }
)

foreach ($variant in $variants) {
    $executablePath = Join-Path $resolvedBuildDir "$($variant.Target)_artefacts/Release/Standalone/$($variant.Executable)"
    if (-not (Test-Path $executablePath)) {
        throw "Missing Standalone executable for $($variant.Product): $executablePath"
    }

    $suffix = if ($SnapshotSha) { "-$SnapshotSha" } else { "" }
    $archiveName = "$($variant.Product)-$Version$suffix-win-standalone.zip"
    $archivePath = Join-Path $resolvedOutputDir $archiveName

    if (Test-Path $archivePath) {
        Remove-Item $archivePath -Force
    }

    Compress-Archive -Path $executablePath -DestinationPath $archivePath -CompressionLevel Optimal
}

Write-Host "Packaged VST3 and Standalone artifacts in $resolvedOutputDir"
