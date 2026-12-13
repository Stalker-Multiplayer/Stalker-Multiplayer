#Requires -Version 5.1
param(
    [ValidateSet('Test', 'DM', 'BR')][string]$Mode = 'Test',
    [switch]$SmokeTest,
    [switch]$ZoneCircle,
    [ValidateRange(1, 1800)][int]$TimeoutSeconds = 180
)

$ErrorActionPreference = 'Stop'
if ($ZoneCircle -and (!$SmokeTest -or $Mode -ne 'BR')) {
    throw '-ZoneCircle requires TestMultiplayer.bat -Mode BR'
}
$root = Split-Path -Parent $PSScriptRoot
$project = Join-Path $root 'StalkerMP.uproject'
$run = Join-Path $root ("Saved\Logs\Local-{0}-{1}" -f (Get-Date -Format yyyyMMdd-HHmmss), $PID)
New-Item -ItemType Directory -Path $run | Out-Null
Write-Host "Session logs: $run"

# FindUE427.bat sets UE427_ROOT for both entry points.
$editor = Join-Path $env:UE427_ROOT 'Engine\Binaries\Win64\UE4Editor.exe'
$port = 7778
$queryPort = 27017
if ($SmokeTest) {
    $editor = Join-Path $env:UE427_ROOT 'Engine\Binaries\Win64\UE4Editor-Cmd.exe'
    $port = 17778
    $queryPort = 37017
}

function Start-LocalInstance([string]$Name, [string]$Options) {
    $log = Join-Path $run "$Name.log"
    $arguments = "`"$project`" $Options -NoSteam -abslog=`"$log`""
    if ($SmokeTest) {
        $settings = Join-Path $run $Name
        New-Item -ItemType Directory -Path $settings | Out-Null
        if ($Name -eq 'Server') {
            Copy-Item -LiteralPath (Join-Path $root "GameFiles\ConfigExamples\Server_$Mode.cfg") -Destination $settings
            if ($ZoneCircle) {
                Add-Content -LiteralPath (Join-Path $settings 'Server_BR.cfg') -Value "`nBR_UseZoneCircle=1" -Encoding ASCII
            }
        }
        $arguments += " -SettingsDir=`"$settings`" -unattended -NullRHI -NoSound -NoSplash -NoCrashDialog -ForceLogFlush"
    } else {
        $arguments += ' -log'
    }
    $process = Start-Process -FilePath $editor -ArgumentList $arguments -PassThru -WindowStyle Hidden
    return [pscustomobject]@{ Name = $Name; Process = $process; Log = $log }
}

function Wait-LocalEvent($Instance, [string]$Pattern) {
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while ($timer.Elapsed.TotalSeconds -lt $TimeoutSeconds) {
        if ($Instance.Process.HasExited) {
            throw "$($Instance.Name) exited with code $($Instance.Process.ExitCode). See $($Instance.Log)"
        }
        if (Test-Path -LiteralPath $Instance.Log) {
            $log = Get-Content -LiteralPath $Instance.Log -Raw
            if ($log -match 'Fatal error:|Ensure condition failed:|LogNet: Error:|LogScript: Warning: Accessed None|LogStalkerSettings: Warning: Cannot read server config|LogStalkerPlayer: Warning: Failed to spawn') {
                throw "$($Instance.Name) reported '$($Matches[0])'. See $($Instance.Log)"
            }
            if ($log -match $Pattern) {
                Write-Host "$($Instance.Name) $($Matches[0])"
                return
            }
        }
        Start-Sleep -Milliseconds 300
    }
    throw "Timeout waiting for '$Pattern' in $($Instance.Log)"
}

$instances = @()
$keepServer = $false
try {
    $server = Start-LocalInstance Server "-server -Port=$port -QueryPort=$queryPort -ServerConfig=Server_$Mode.cfg"
    $instances += $server
    # ServerStartLevel listens before travel. Wait for the gameplay sublevel on the destination map.
    $map = if ($SmokeTest -and $Mode -eq 'Test') { 'Develop' } else { '\S+' }
    Wait-LocalEvent $server "LogStalkerGameMode: Sublevel loaded map=$map mode=$Mode\b"
    if (!$SmokeTest) {
        $keepServer = $true
        return
    }

    foreach ($count in 1, 2) {
        $client = Start-LocalInstance "Client$count" "127.0.0.1:$port -game"
        $instances += $client
        Wait-LocalEvent $server "LogStalkerNetwork: Authority players=$count\b"
        foreach ($peer in $instances | Select-Object -Skip 1) {
            Wait-LocalEvent $peer "LogStalkerNetwork: Replicated players=$count\b"
        }
    }
    if ($Mode -ne 'Test') {
        foreach ($peer in $instances | Select-Object -Skip 1) {
            Wait-LocalEvent $peer 'LogStalkerNetwork: Replicated match=EMatchState::Ongoing'
        }
        # Compare the match forecast, not the earlier time warp during the countdown.
        $serverLog = Get-Content -LiteralPath $server.Log -Raw
        if ($serverLog -notmatch '(?s) -> EMatchState::Ongoing.*?LogStalkerWeather: \S+ (forecast seed=[^\r\n]+)') {
            throw "No match forecast in $($server.Log)"
        }
        $forecast = [regex]::Escape($Matches[1])
        foreach ($peer in $instances | Select-Object -Skip 1) {
            Wait-LocalEvent $peer "LogStalkerWeather: \S+ $forecast"
        }
        if ($ZoneCircle) {
            Wait-LocalEvent $server 'LogStalkerGameMode: Zone stages=[1-9]\d* duration=[1-9]\d*s'
        }
    }
    Write-Host 'PASS: both clients received the replicated player count.'
} finally {
    if (!$keepServer) {
        foreach ($instance in $instances) {
            if (!$instance.Process.HasExited) {
                Stop-Process -InputObject $instance.Process -Force -ErrorAction SilentlyContinue
                $null = $instance.Process.WaitForExit(10000)
            }
        }
    }
}
