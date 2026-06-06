$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$outputPath = Join-Path $projectRoot "cs_betau_native.exe"
$raylibRoot = Join-Path $projectRoot "engine\raylib\src"
$includeRoot = Join-Path $projectRoot "native\include"
$gccCommand = Get-Command gcc -ErrorAction Stop
$gccBin = Split-Path -Parent $gccCommand.Source

# Keep gcc helper programs such as cc1.exe loading the matching MSYS2/ucrt64 DLLs.
$env:PATH = "$gccBin;$env:PATH"

$sources = @(
    (Join-Path $projectRoot "native\src\core\audio.c"),
    (Join-Path $projectRoot "native\src\core\assets.c"),
    (Join-Path $projectRoot "native\src\game\arena_dust2_blockout.c"),
    (Join-Path $projectRoot "native\src\platform\main_windows.c"),
    (Join-Path $projectRoot "native\src\render\ui_render.c"),
    (Join-Path $projectRoot "native\src\render\viewmodel_render.c"),
    (Join-Path $projectRoot "native\src\render\world_render.c"),
    (Join-Path $projectRoot "native\src\game\runtime.c")
)

& gcc `
    $sources `
    "-I$raylibRoot" `
    "-I$includeRoot" `
    "-L$raylibRoot" `
    -lraylib -lopengl32 -lgdi32 -lwinmm `
    "-o" $outputPath

if ($LASTEXITCODE -ne 0)
{
    throw "gcc failed with exit code $LASTEXITCODE"
}

if (-not (Test-Path $outputPath))
{
    throw "Build completed without producing $outputPath"
}

Write-Host "Built $outputPath"
