#Requires -Version 5.1
# Keep arbitrary UE options unbound. PowerShell -File passes them through to both clients.
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\..\FindUE59.ps1"
$map = 'Develop'
$clientCount = 1
$i = 0
if ($args[$i] -in 'Develop', 'Zaton') { $map = $args[$i++] }
if ($args[$i] -match '^\d+$') { $clientCount = [int]$args[$i++] }
if ($clientCount -notin 1,2 -or ($i -lt $args.Count -and $args[$i] -notlike '-*')) {
    throw 'Usage: StartLocal.ps1 [Develop|Zaton] [1|2] [-NoDevTools] [UE client options]'
}
$options = @($args | Select-Object -Skip $i)
if ($options -match '^-(abslog|log|server|port|queryport)(=|$)') {
    throw 'The local launcher manages server, port and log options.'
}

$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$project = Join-Path $root 'StalkerMP.uproject'
$editor = Join-Path $env:UE59_ROOT 'Engine\Binaries\Win64\UnrealEditor.exe'
$run = Join-Path $root ("Saved\Logs\Local-{0}-{1}" -f (Get-Date -Format yyyyMMdd-HHmmss), $PID)
$settings = New-Item -ItemType Directory -Path "$run\Server" -Force
Write-Host "Session logs: $run"
$config = Get-Content -LiteralPath "$root\GameFiles\ConfigExamples\Server_Zone.cfg"
$config -replace '^Maps=.*$', "Maps=$map" | Set-Content -LiteralPath "$settings\Server_Zone.cfg" -Encoding ASCII

function Start-ZoneProcess([string]$Name, [string]$Arguments) {
    $log = Join-Path $run "$Name.log"
    $common = '-NoSteam -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
    $style = if ($Name -eq 'Server') { 'Hidden' } else { 'Normal' }
    $process = Start-Process -FilePath $editor -ArgumentList "`"$project`" $Arguments $common -abslog=`"$log`"" -PassThru -WindowStyle $style
    Write-Host "$Name PID $($process.Id)"
    return $process
}

function Wait-ZonePort($Server) {
    # ServerStartLevel already has a listener. Travel can bind a different port.
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while ($timer.Elapsed.TotalSeconds -lt 180) {
        if ($Server.WaitForExit(300)) { throw "Server exited. See $run\Server.log" }
        $log = Get-Content -LiteralPath "$run\Server.log" -Raw -ErrorAction SilentlyContinue
        if (!$log) { continue }
        if ($log -match 'Fatal error:|Ensure condition failed:|LogNet: Error:|LogStalkerSettings: Warning: Cannot read server config|LogStalkerPlayer: (Error:|Warning: Failed to (spawn|possess))') {
            throw "Server reported $($Matches[0]). See $run\Server.log"
        }
        if ($log -match "LogStalkerGameMode: Sublevel loaded map=$map mode=Zone\b" -and
            $log -match 'Zone ready lootSpots=[1-9]\d* players=0') {
            $listeners = [regex]::Matches($log, 'LogNet: [^\r\n]*?IpNetDriver listening on port (\d+)')
            if ($listeners.Count -ge 2) { return [int]$listeners[$listeners.Count - 1].Groups[1].Value }
        }
    }
    throw "Timeout waiting for Zone. See $run\Server.log"
}

$serverArgs = "-server -Port=7778 -QueryPort=27017 -ServerConfig=Server_Zone.cfg -SettingsDir=`"$settings`""
if ($options -notcontains '-NoDevTools') { $serverArgs += ' -DevTools' }
$clientArgs = foreach ($option in $options) {
    if ($option -eq '-NoDevTools') { continue }
    if ($option -match '\s') { $option -replace '^([^=]+=)?(.*)$', '$1"$2"' } else { $option }
}

$server = $null
$clients = @()
try {
    $server = Start-ZoneProcess Server $serverArgs
    $port = Wait-ZonePort $server
    Write-Host "Zone ready at 127.0.0.1:$port"
    foreach ($index in 1..$clientCount) {
        $clients += Start-ZoneProcess "Client$index" "127.0.0.1:$port -game $clientArgs"
    }
    while ($clients | Where-Object { !$_.HasExited }) {
        if ($server.WaitForExit(500)) { throw "Server stopped. See $run\Server.log" }
    }
    foreach ($client in $clients) {
        if ($client.ExitCode -ne 0) { throw "Client $($client.Id) exited with code $($client.ExitCode). See $run" }
    }
} finally {
    foreach ($process in $clients + @($server)) {
        if ($process -and !$process.HasExited) {
            Stop-Process -InputObject $process -Force -ErrorAction SilentlyContinue
            $null = $process.WaitForExit(10000)
        }
    }
}
