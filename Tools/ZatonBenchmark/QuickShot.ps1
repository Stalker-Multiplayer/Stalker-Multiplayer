#Requires -Version 5.1
param(
    [switch]$BuildGame,
    [switch]$VisualShot,
    [string]$Weather = "",
    [ValidateRange(60, 600)][int]$TimeoutSeconds = 180
)

$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\..\FindUE59.ps1"
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$project = Join-Path $root 'StalkerMP.uproject'
$stagedExe = Join-Path $root 'Saved\StagedBuilds\Windows\StalkerMP\Binaries\Win64\StalkerMP.exe'

if ($BuildGame) {
    $ubt = Join-Path $env:UE59_ROOT 'Engine\Build\BatchFiles\Build.bat'
    Write-Host 'Building StalkerMP (Development Win64) without cook/package...'
    & $ubt StalkerMP Win64 Development $project -WaitMutex -NoHotReload
    if ($LASTEXITCODE -ne 0) { throw "StalkerMP build failed with $LASTEXITCODE" }
    $builtExe = Join-Path $root 'Binaries\Win64\StalkerMP.exe'
    if (Test-Path -LiteralPath $builtExe) {
        Copy-Item -LiteralPath $builtExe -Destination $stagedExe -Force
    }
}

if (!(Test-Path -LiteralPath $stagedExe)) {
    throw 'Missing staged StalkerMP.exe. Run Tools\ZatonBenchmark\Run.ps1 once first to stage content.'
}

$output = Join-Path $root ("Saved\ZatonBenchmark\quickshot-{0}-{1}" -f (Get-Date -Format yyyyMMdd-HHmmss), $PID)
$dir = Join-Path $output 'run-01'
New-Item -ItemType Directory -Path $dir | Out-Null
Copy-Item -LiteralPath "$PSScriptRoot\Video.cfg" -Destination $dir

Write-Host "Zaton QuickShot (1 run, no cook): $output"
$options = '/Game/Levels/StalkerLevels/Level_Zaton/Zaton -PreviewMap -ZatonBenchmark -FixedSeed ' +
    '-NoSteam -NoSound -NoSplash -NoCrashDialog -unattended -dx12 -windowed -ResX=1920 -ResY=1080 ' +
    '-ForceRes -RenderOffScreen -ForceLogFlush -ExecCmds="r.Nanite 0" ' +
    ('-UserDir="{0}" -SettingsDir="{0}" -abslog="{0}\run.log"' -f $dir)
if ($VisualShot) { $options += ' -VisualShot' }
if ($Weather.Trim()) { $options += (' -BenchmarkWeather={0}' -f $Weather.Trim()) }

$timer = [Diagnostics.Stopwatch]::StartNew()
$game = Start-Process -FilePath $stagedExe -ArgumentList $options -WorkingDirectory (Split-Path $stagedExe) -PassThru -WindowStyle Hidden
try {
    while (!$game.WaitForExit(500)) {
        if ($timer.Elapsed.TotalSeconds -gt $TimeoutSeconds) { throw "Timeout. See $dir\run.log" }
    }
    if ($game.ExitCode -ne 0) { throw "Game exited with $($game.ExitCode). See $dir\run.log" }
} finally {
    if (!$game.HasExited) { Stop-Process -InputObject $game -Force }
    $game.Dispose()
}

if (!(Select-String -LiteralPath "$dir\run.log" -SimpleMatch 'ZatonBenchmark v2 finished' -Quiet)) {
    throw "Incomplete quickshot. Check $dir\run.log"
}

$shotsDir = Join-Path $dir 'Saved\Screenshots\Windows'
Write-Host ("Done in {0:F1}s. Screenshots: {1}" -f $timer.Elapsed.TotalSeconds, $shotsDir)
Get-ChildItem -LiteralPath $shotsDir -Filter '*.png' -ErrorAction SilentlyContinue | ForEach-Object {
    Write-Host "  $($_.FullName)"
}
