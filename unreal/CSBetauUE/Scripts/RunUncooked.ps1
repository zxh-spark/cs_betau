$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $PSScriptRoot
$uproject = Join-Path $projectRoot "CSBetauUE.uproject"
$editor = "E:\software\UE_5.4\Engine\Binaries\Win64\UnrealEditor.exe"

if (-not (Test-Path $editor))
{
    throw "UnrealEditor.exe was not found at $editor"
}

# Use this for development runs before cooking. Running Binaries\Win64\CSBetauUE.exe directly
# requires cooked content and will fail with a missing global shader library.
& $editor $uproject -game -log
