param(
    [ValidateRange(1,5000)][int]$GamesPerCohort = 100,
    [string]$SimulationRoot = 'C:\WORK\Board Games\Hook or Crook\simulation',
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
    [switch]$Build
)
$ErrorActionPreference = 'Stop'
$ProjectRoot = Split-Path $PSScriptRoot -Parent
$Project = Join-Path $ProjectRoot 'unreal.uproject'
$Python = Join-Path $EngineRoot 'Engine\Binaries\ThirdParty\Python3\Win64\python.exe'
Push-Location $SimulationRoot
try {
    & $Python -B -m unittest discover -s tests -v
    if ($LASTEXITCODE -ne 0) { throw 'Python simulation regression tests failed.' }
    & $Python -B (Join-Path $SimulationRoot 'tools\export_unreal_contract.py') --output (Join-Path $ProjectRoot 'Tests\Simulation')
    if ($LASTEXITCODE -ne 0) { throw 'Contract export failed.' }
} finally { Pop-Location }
if ($Build) {
    & (Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat') HookOrCrookEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE
    if ($LASTEXITCODE -ne 0) { throw 'Unreal build failed.' }
}
& (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe') $Project '-ExecCmds=Automation RunTests HookOrCrook.;Quit' '-TestExit=Automation Test Queue Empty' "-HookBalanceGames=$GamesPerCohort" "-abslog=$(Join-Path $ProjectRoot 'Saved\Logs\SimulationAudit.log')" -unattended -nullrhi -nosplash -nop4 -nosound
if ($LASTEXITCODE -ne 0) { throw 'Unreal regression tests failed. See Saved/Logs/SimulationAudit.log.' }
& $Python -B (Join-Path $SimulationRoot 'tools\summarize_unreal.py') --matches (Join-Path $ProjectRoot 'Saved\Simulation\unreal_matches.csv') --output (Join-Path $ProjectRoot 'Saved\Simulation\unreal_balance.json') --source (Join-Path $ProjectRoot 'Source\HookOrCrook')
if ($LASTEXITCODE -ne 0) { throw 'Unreal balance report failed.' }
