#Requires -Version 5.1
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\FindUE59.ps1"
$root = Split-Path -Parent $PSScriptRoot
$oldCache = ${env:UE-LocalDataCachePath}
$oldZen = ${env:UE-ZenDataPath}
try {
    # UAT can start Zen before loading project settings. Only the client cook uses WindowsGame.
    ${env:UE-LocalDataCachePath} = "$root\DerivedDataCache"
    ${env:UE-ZenDataPath} = "$root\DerivedDataCache\Zen"
    & "$env:UE59_ROOT\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun `
        "-project=$root\StalkerMP.uproject" -noP4 -unattended -utf8output `
        -platform=Win64 -clientconfig=Development -build -cook -stage -pak `
        "-AdditionalCookerOptions=-CustomConfig=WindowsGame"
    if ($LASTEXITCODE) { throw "BuildCookRun failed ($LASTEXITCODE)" }
} finally {
    ${env:UE-LocalDataCachePath} = $oldCache
    ${env:UE-ZenDataPath} = $oldZen
}
