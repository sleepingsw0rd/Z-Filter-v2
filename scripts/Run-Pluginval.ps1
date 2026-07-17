param(
    [Parameter(Mandatory = $true)]
    [string]$PluginvalPath,
    [string]$BuildDir = "build",
    [ValidateRange(1, 10)]
    [int]$StrictnessLevel = 5
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$resolvedPluginvalPath = (Resolve-Path $PluginvalPath).Path
$resolvedBuildDir = if ([System.IO.Path]::IsPathRooted($BuildDir)) {
    $BuildDir
} else {
    Join-Path $repoRoot $BuildDir
}

$bundles = @(
    "ZFilter2_artefacts/Release/VST3/Z-Filter2.vst3",
    "ZFilterMini2_artefacts/Release/VST3/Z-FilterMini2.vst3",
    "ZFilterXL2_artefacts/Release/VST3/Z-FilterXL2.vst3"
)

$logDir = Join-Path $resolvedBuildDir "pluginval-logs"
New-Item -ItemType Directory -Force -Path $logDir | Out-Null

foreach ($relativeBundle in $bundles) {
    $bundlePath = Join-Path $resolvedBuildDir $relativeBundle
    if (-not (Test-Path $bundlePath)) {
        throw "Missing VST3 bundle for pluginval: $bundlePath"
    }

    $bundleName = [System.IO.Path]::GetFileNameWithoutExtension($bundlePath)
    $stdoutPath = Join-Path $logDir "$bundleName.stdout.log"
    $stderrPath = Join-Path $logDir "$bundleName.stderr.log"

    $process = Start-Process `
        -FilePath $resolvedPluginvalPath `
        -ArgumentList @("--strictness-level", $StrictnessLevel, $bundlePath) `
        -Wait `
        -PassThru `
        -WindowStyle Hidden `
        -RedirectStandardOutput $stdoutPath `
        -RedirectStandardError $stderrPath

    if (Test-Path $stdoutPath) {
        Get-Content $stdoutPath
    }

    if (Test-Path $stderrPath) {
        Get-Content $stderrPath | Write-Error
    }

    if ($process.ExitCode -ne 0) {
        throw "pluginval failed for $bundlePath with exit code $($process.ExitCode)"
    }
}
