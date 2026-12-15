#Requires -Version 5.1
param(
    [ValidateSet('Develop','Zaton')][string]$Map = 'Develop',
    [ValidateRange(1,1800)][int]$TimeoutSeconds = 180,
    [ValidateRange(0,1800)][int]$ProfileSeconds = 0,
    [string]$ProjectRoot,
    [switch]$EarlyJoin
)

$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\..\FindUE59.ps1"
if ($ProjectRoot -and !$ProfileSeconds) { throw '-ProjectRoot requires -ProfileSeconds.' }
if ($EarlyJoin -and $ProfileSeconds) { throw '-EarlyJoin and -ProfileSeconds use different startup sequences.' }
if (!$ProjectRoot) { $ProjectRoot = "$PSScriptRoot\..\.." }
$project = (Resolve-Path -LiteralPath (Join-Path $ProjectRoot 'StalkerMP.uproject')).Path
$run = Join-Path (Split-Path $project) ("Saved\Gauntlet\Zone-{0}-{1}" -f (Get-Date -Format yyyyMMdd-HHmmss), $PID)
New-Item -ItemType Directory -Path $run | Out-Null
Write-Host "Zone artifacts: $run"
& "$env:UE59_ROOT\Engine\Build\BatchFiles\RunUAT.bat" "-ScriptDir=$PSScriptRoot\Gauntlet" RunUnreal `
    "-project=$project" -build=editor -platform=Win64 "-test=StalkerMP.Zone" "-ZoneMap=$Map" `
    "-ZoneTimeout=$TimeoutSeconds" "-ProfileSeconds=$ProfileSeconds" "-ZoneEarlyJoin=$([int]$EarlyJoin.IsPresent)" "-ZoneRun=$run" `
    "-tempdir=$run" -NullRHI -NoP4
exit $LASTEXITCODE
