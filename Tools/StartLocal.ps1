#Requires -Version 5.1
# Leave UE switches unbound so PowerShell passes them through to each client.
$ErrorActionPreference = 'Stop'
$map = 'Develop'
$clients = 1
$i = 0
if ($args[$i] -in 'Develop', 'Zaton') {
    $map = $args[$i++]
}
if ($args[$i] -eq 'Zone') { $i++ } # Older local launch shortcuts
if ($args[$i] -match '^\d+$') { $clients = [int]$args[$i++] }
if ($clients -lt 1 -or $clients -gt 2 -or ($i -lt $args.Count -and $args[$i] -notlike '-*')) {
    throw 'Usage: StartLocal.bat [Develop|Zaton] [1|2] [-NoDevTools] [UE4 client options]'
}
$options = @($args | Select-Object -Skip $i)
if ($options -match '^-(abslog|log|server|port|queryport)(=|$)') {
    throw 'The local launcher manages server, port and log options.'
}
$devTools = $options -notcontains '-NoDevTools'
$options = @($options | Where-Object { $_ -ne '-NoDevTools' })
& "$PSScriptRoot\LocalServer.ps1" -Map $map -DevTools:$devTools -ClientCount $clients -ClientOptions $options
