#Requires -Version 5.1
param(
    [ValidateSet('Develop', 'Zaton')][string]$Map = 'Develop',
    [ValidateSet('Test', 'Zone')][string]$Mode = 'Test',
    [ValidateRange(1, 2)][int]$ClientCount = 1,
    [string[]]$ClientOptions = @(),
    [switch]$SmokeTest,
    [ValidateRange(1, 1800)][int]$TimeoutSeconds = 180
)

$ErrorActionPreference = 'Stop'
$configName = "Server_$Mode.cfg"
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
    if ($SmokeTest -or $Name -eq 'Server') {
        $settings = Join-Path $run $Name
        New-Item -ItemType Directory -Path $settings | Out-Null
        if ($Name -eq 'Server') {
            $config = Get-Content -LiteralPath (Join-Path $root "GameFiles\ConfigExamples\$configName")
            if ($SmokeTest -and $Mode -eq 'Zone') {
                $config = $config -replace '^Zone_DayLengthMinutes=.*$', 'Zone_DayLengthMinutes=1'
            }
            $config -replace '^Maps=.*$', "Maps=$Map" | Set-Content -LiteralPath (Join-Path $settings $configName) -Encoding ASCII
        } else {
            # Keep headless clients at a consistent frame rate.
            Set-Content -LiteralPath (Join-Path $settings 'Video.cfg') -Value 'FPSLimit=60' -Encoding ASCII
        }
        $arguments += " -SettingsDir=`"$settings`""
    }
    if ($SmokeTest) {
        $arguments += ' -unattended -NullRHI -NoSound -NoSplash -NoCrashDialog -ForceLogFlush'
    } elseif ($Name -ne 'Server') {
        foreach ($option in $ClientOptions) {
            if ($option -match '\s') {
                # UE parses values containing spaces as -Key="value with spaces".
                $option = $option -replace '^([^=]+=)?(.*)$', '$1"$2"'
            }
            $arguments += " $option"
        }
    }
    $style = if ($SmokeTest -or $Name -eq 'Server') { 'Hidden' } else { 'Normal' }
    $process = Start-Process -FilePath $editor -ArgumentList $arguments -PassThru -WindowStyle $style
    return [pscustomobject]@{ Name = $Name; Process = $process; Log = $log }
}

function Wait-LocalEvent($Instance, [string]$Pattern, [int]$Occurrences = 1) {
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
            $events = [regex]::Matches([string]$log, $Pattern)
            if ($events.Count -ge $Occurrences) {
                Write-Host "$($Instance.Name) $($events[$Occurrences - 1].Value)"
                return
            }
        }
        Start-Sleep -Milliseconds 300
    }
    throw "Timeout waiting for '$Pattern' in $($Instance.Log)"
}

$instances = @()
try {
    $server = Start-LocalInstance Server "-server -Port=$port -QueryPort=$queryPort -ServerConfig=$configName"
    $instances += $server
    # ServerStartLevel listens before travel. Wait for the gameplay sublevel on the destination map.
    Wait-LocalEvent $server "LogStalkerGameMode: Sublevel loaded map=$Map mode=$Mode\b"
    if ($Mode -eq 'Zone') {
        Wait-LocalEvent $server 'Zone ready lootSpots=[1-9]\d* players=0'
    }
    # Travel rebinds the socket. UE may have selected another port if the requested one was busy.
    $log = Get-Content -LiteralPath $server.Log -Raw
    $listeners = [regex]::Matches($log, 'LogNet: GameNetDriver .*? listening on port (\d+)')
    if ($listeners.Count -lt 2 -or $server.Process.HasExited) {
        throw "No gameplay listener found for this server. See $($server.Log)"
    }
    $port = [int]$listeners[$listeners.Count - 1].Groups[1].Value
    Write-Host "Server PID $($server.Process.Id) ready at 127.0.0.1:$port"

    if (!$SmokeTest) {
        $clients = @()
        foreach ($index in 1..$ClientCount) {
            $client = Start-LocalInstance "Client$index" "127.0.0.1:$port -game"
            $instances += $client
            $clients += $client
            Write-Host "Client$index PID $($client.Process.Id)"
        }
        # Keep the session alive while any of its client windows are open.
        while ($clients | Where-Object { !$_.Process.HasExited }) {
            if ($server.Process.WaitForExit(500)) { throw "Server stopped. See $($server.Log)" }
        }
        foreach ($client in $clients) {
            if ($client.Process.ExitCode -ne 0) {
                throw "$($client.Name) exited with code $($client.Process.ExitCode). See $($client.Log)"
            }
        }
        return
    }

    if ($Mode -eq 'Zone') {
        # A second forecast must start while the server is still empty.
        $forecast = 'forecast seed=\d+ clock=\d+->\d+ duration=15s keys=\d+ weather=\S+'
        Wait-LocalEvent $server $forecast 2
    }
    foreach ($count in 1, 2) {
        $client = Start-LocalInstance "Client$count" "127.0.0.1:$port -game"
        $instances += $client
        Wait-LocalEvent $server "LogStalkerNetwork: Authority players=$count\b"
        if ($Mode -eq 'Zone') {
            Wait-LocalEvent $server 'Entered Zone controller=\S+ clock=\d+' $count
        }
        foreach ($peer in $instances | Select-Object -Skip 1) {
            Wait-LocalEvent $peer "LogStalkerNetwork: Replicated players=$count\b"
        }
    }
    if ($Mode -eq 'Zone') {
        $log = Get-Content -LiteralPath $server.Log -Raw
        $next = [regex]::Matches($log, $forecast).Count + 1
        Wait-LocalEvent $server $forecast $next
        $log = Get-Content -LiteralPath $server.Log -Raw
        $expected = [regex]::Matches($log, $forecast)[$next - 1].Value
        foreach ($peer in $instances | Select-Object -Skip 1) {
            Wait-LocalEvent $peer ([regex]::Escape($expected))
        }
        if ([regex]::Matches($log, 'Zone ready ').Count -ne 1) { throw 'Zone initialized more than once' }
        Write-Host 'PASS: Zone advanced without players and both clients received the same forecast.'
    }
    Write-Host 'PASS: both clients received the replicated player count.'
} finally {
    foreach ($instance in $instances) {
        if (!$instance.Process.HasExited) {
            Stop-Process -InputObject $instance.Process -Force -ErrorAction SilentlyContinue
            $null = $instance.Process.WaitForExit(10000)
        }
    }
}
