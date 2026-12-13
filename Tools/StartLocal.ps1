#Requires -Version 5.1
# Leave UE switches unbound so PowerShell passes them through to each client.
$ErrorActionPreference = 'Stop'
$map = 'Develop'
$mode = 'Test'
$clients = 1
$i = 0
if ($args[$i] -in 'Develop', 'Zaton') {
    $map = $args[$i++]
    if ($map -eq 'Zaton') { $mode = 'Zone' }
}
if ($args[$i] -in 'Test', 'Zone') { $mode = $args[$i++] }
if ($args[$i] -match '^\d+$') { $clients = [int]$args[$i++] }
if ($clients -lt 1 -or $clients -gt 2 -or ($i -lt $args.Count -and $args[$i] -notlike '-*')) {
    throw 'Usage: StartLocal.bat [Develop|Zaton] [Test|Zone] [1|2] [UE4 client options]'
}
$options = @($args | Select-Object -Skip $i)
if ($options -match '^-(abslog|log|server|port|queryport)(=|$)') {
    throw 'The local launcher manages server, port and log options.'
}
& "$PSScriptRoot\LocalServer.ps1" -Map $map -Mode $mode -ClientCount $clients -ClientOptions $options
