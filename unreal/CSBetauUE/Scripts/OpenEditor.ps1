$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$uproject = Join-Path $projectRoot "CSBetauUE.uproject"
$editor = "E:\software\UE_5.4\Engine\Binaries\Win64\UnrealEditor.exe"

if (-not (Test-Path $editor))
{
    throw "UnrealEditor.exe was not found at $editor"
}

& $editor $uproject
