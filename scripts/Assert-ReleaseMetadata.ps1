param(
    [string]$BuildDir = "build",
    [string]$Version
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

$variants = @(
    @{ Target = "ZFilter2"; Product = "Z-Filter2"; Bundle = "Z-Filter2.vst3"; Standalone = "Z-Filter2.exe" },
    @{ Target = "ZFilterMini2"; Product = "Z-FilterMini2"; Bundle = "Z-FilterMini2.vst3"; Standalone = "Z-FilterMini2.exe" },
    @{ Target = "ZFilterXL2"; Product = "Z-FilterXL2"; Bundle = "Z-FilterXL2.vst3"; Standalone = "Z-FilterXL2.exe" }
)

foreach ($variant in $variants) {
    $bundleDir = Join-Path $resolvedBuildDir "$($variant.Target)_artefacts/Release/VST3/$($variant.Bundle)"
    $moduleInfoPath = Join-Path $bundleDir "Contents/Resources/moduleinfo.json"

    if (-not (Test-Path $moduleInfoPath)) {
        throw "Missing moduleinfo.json for $($variant.Product): $moduleInfoPath"
    }

    $moduleInfoRaw = Get-Content $moduleInfoPath -Raw
    $moduleInfoJson = [regex]::Replace($moduleInfoRaw, ",(\s*[}\]])", '$1')
    $moduleInfo = $moduleInfoJson | ConvertFrom-Json

    if ($moduleInfo.Name -ne $variant.Product) {
        throw "Unexpected module name for $($variant.Product): $($moduleInfo.Name)"
    }

    if ($moduleInfo.Version -ne $Version) {
        throw "Unexpected module version for $($variant.Product): $($moduleInfo.Version) (expected $Version)"
    }

    $standalonePath = Join-Path $resolvedBuildDir "$($variant.Target)_artefacts/Release/Standalone/$($variant.Standalone)"
    if (-not (Test-Path $standalonePath)) {
        throw "Missing Standalone executable for $($variant.Product): $standalonePath"
    }

    $standaloneInfo = (Get-Item $standalonePath).VersionInfo
    if ($standaloneInfo.ProductName -ne $variant.Product) {
        throw "Unexpected Standalone product name for $($variant.Product): $($standaloneInfo.ProductName)"
    }

    if ($standaloneInfo.ProductVersion -ne $Version) {
        throw "Unexpected Standalone version for $($variant.Product): $($standaloneInfo.ProductVersion) (expected $Version)"
    }
}

Write-Host "Release metadata verified for version $Version."
