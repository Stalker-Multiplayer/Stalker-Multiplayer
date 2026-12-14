#Requires -Version 5.1
param(
    [ValidateRange(1, 30)][int]$Runs = 3,
    [switch]$SkipPackage,
    [ValidateRange(60, 1800)][int]$TimeoutSeconds = 240
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$python = Join-Path $env:UE59_ROOT 'Engine\Binaries\ThirdParty\Python3\3.13\Win64\python.exe'
$exe = Join-Path $root 'Saved\StagedBuilds\Windows\StalkerMP\Binaries\Win64\StalkerMP.exe'
if (!(Test-Path -LiteralPath $python)) { throw "Missing Unreal Python: $python" }
if (!$SkipPackage) {
    & (Join-Path $root 'PackageGame.bat')
    if ($LASTEXITCODE) { throw "PackageGame.bat failed ($LASTEXITCODE)" }
}
if (!(Test-Path -LiteralPath $exe)) { throw 'Run BenchmarkZaton.bat without -SkipPackage first.' }

$output = Join-Path $root ("Saved\ZatonBenchmark\{0}-{1}" -f (Get-Date -Format yyyyMMdd-HHmmss), $PID)
New-Item -ItemType Directory -Path $output | Out-Null
Write-Host "Zaton benchmark v2: $output"
$gameArgs = '/Game/Levels/StalkerLevels/Level_Zaton/Zaton -PreviewMap -ZatonBenchmark -FixedSeed ' +
    '-NoSteam -NoSound -NoSplash -NoCrashDialog -unattended -dx12 -windowed -ResX=1920 -ResY=1080 ' +
    '-ForceRes -RenderOffScreen -ForceLogFlush -ExecCmds="r.Nanite 0"'

for ($i = 1; $i -le $Runs; $i++) {
    $dir = Join-Path $output ('run-{0:D2}' -f $i)
    New-Item -ItemType Directory -Path $dir | Out-Null
    Copy-Item -LiteralPath "$PSScriptRoot\Video.cfg" -Destination $dir
    # A private Unreal user directory prevents older CSVs and screenshots entering a new run.
    $options = $gameArgs + (' -UserDir="{0}" -SettingsDir="{0}" -abslog="{0}\run.log"' -f $dir)
    Write-Host "Run $i/$Runs"
    $timer = [Diagnostics.Stopwatch]::StartNew()
    $game = Start-Process -FilePath $exe -ArgumentList $options -WorkingDirectory (Split-Path $exe) -PassThru -WindowStyle Hidden
    $ram = 0L
    $vram = $null
    try {
        while (!$game.WaitForExit(550)) {
            if ($timer.Elapsed.TotalSeconds -gt $TimeoutSeconds) { throw "Timeout. See $dir\run.log" }
            $game.Refresh()
            $ram = [Math]::Max($ram, $game.WorkingSet64)
            $gpu = Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory `
                -Filter "Name LIKE 'pid_$($game.Id)_%'" -ErrorAction SilentlyContinue
            foreach ($sample in $gpu) {
                if ($sample.Name -like "pid_$($game.Id)_*" -and $sample.DedicatedUsage -gt $vram) {
                    $vram = $sample.DedicatedUsage
                }
            }
        }
        if ($game.ExitCode -ne 0) { throw "Game exited with $($game.ExitCode). See $dir\run.log" }
    } finally {
        if (!$game.HasExited) { Stop-Process -InputObject $game -Force }
        $game.Dispose()
    }
    @{PeakRAMBytes=$ram; PeakVRAMBytes=$vram; ExecutableTime=(Get-Item $exe).LastWriteTimeUtc.ToString('o')} |
        ConvertTo-Json | Set-Content -LiteralPath "$dir\process.json" -Encoding ASCII
    if (!(Select-String -LiteralPath "$dir\run.log" -SimpleMatch 'ZatonBenchmark v2 finished' -Quiet)) {
        throw "Incomplete run. Check $dir\run.log and rebuild without -SkipPackage."
    }
}
& $python -B "$PSScriptRoot\report.py" $output
exit $LASTEXITCODE
