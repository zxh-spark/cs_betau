$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$uproject = Join-Path $projectRoot "CSBetauUE.uproject"
$engineRoot = "E:\software\UE_5.4"
$runUat = Join-Path $engineRoot "Engine\Build\BatchFiles\RunUAT.bat"
$archiveDir = Join-Path $projectRoot "Packages\Win64"

if (-not (Test-Path $runUat))
{
    throw "Unreal Automation Tool was not found at $runUat"
}

$resolvedProjectRoot = [System.IO.Path]::GetFullPath($projectRoot)
$resolvedArchiveDir = [System.IO.Path]::GetFullPath($archiveDir)
if (-not $resolvedArchiveDir.StartsWith($resolvedProjectRoot, [System.StringComparison]::OrdinalIgnoreCase))
{
    throw "Refusing to clean archive directory outside project root: $resolvedArchiveDir"
}

if (Test-Path $resolvedArchiveDir)
{
    Get-ChildItem -LiteralPath $resolvedArchiveDir -Force | Remove-Item -Recurse -Force
}
else
{
    New-Item -ItemType Directory -Path $resolvedArchiveDir | Out-Null
}

& $runUat BuildCookRun `
    "-project=$uproject" `
    -noP4 `
    -platform=Win64 `
    -clientconfig=Development `
    -build `
    -cook `
    -stage `
    -pak `
    -archive `
    "-archivedirectory=$archiveDir"

if ($LASTEXITCODE -ne 0)
{
    throw "Win64 package failed with exit code $LASTEXITCODE"
}

Write-Host "Packaged build written to $archiveDir"
