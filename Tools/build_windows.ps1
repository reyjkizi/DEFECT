param(
    [string]$EngineRoot = "C:\Program Files\Epic Games\UE_5.7",
    [string]$OutputDirectory
)
$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $ProjectRoot "DEFECT.uproject"
$UAT = Join-Path $EngineRoot "Engine\Build\BatchFiles\RunUAT.bat"
if (!(Test-Path -LiteralPath $Project) -or !(Test-Path -LiteralPath $UAT)) {
    throw "DEFECT project or Unreal Engine installation not found."
}
if (!$OutputDirectory) {
    $OutputDirectory = Join-Path (Split-Path -Parent $ProjectRoot) ("DEFECT_Builds\campaign-preview-" + (Get-Date -Format "yyyyMMdd-HHmmss"))
}
if (Test-Path -LiteralPath $OutputDirectory) {
    throw "Use a new output folder to preserve existing builds: $OutputDirectory"
}
& $UAT BuildCookRun "-project=$Project" -noP4 -platform=Win64 -clientconfig=Development -build -cook "-map=/Game/Defect/Maps/Lvl_Sector01+/Game/Defect/Maps/Lvl_Sector02_Power+/Game/Defect/Maps/Lvl_Sector03_Core+/Game/Defect/Maps/Lvl_CaptureLab" -stage -pak -iostore -archive "-archivedirectory=$OutputDirectory" -prereqs -unattended -utf8output "-ubtargs=-MaxParallelActions=2"
if ($LASTEXITCODE -ne 0) { throw "Unreal packaging failed with code $LASTEXITCODE" }
$Exe = Join-Path $OutputDirectory "Windows\DEFECT.exe"
if (!(Test-Path -LiteralPath $Exe)) { throw "Expected game executable not found: $Exe" }
Write-Output "DEFECT_BUILD_READY: $Exe"
