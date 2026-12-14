# Shared by local launch, packaging and Gauntlet. Prefer an explicit installation.
if (!$env:UE59_ROOT) {
    $env:UE59_ROOT = Get-ItemPropertyValue 'HKCU:\Software\Epic Games\Unreal Engine\Builds' '5.9' -ErrorAction SilentlyContinue
}
if (!$env:UE59_ROOT) {
    $env:UE59_ROOT = Get-ItemPropertyValue 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9' InstalledDirectory -ErrorAction SilentlyContinue
}
if (!$env:UE59_ROOT -or !(Test-Path -LiteralPath "$env:UE59_ROOT\Engine\Binaries\Win64\UnrealEditor.exe")) {
    throw 'Set UE59_ROOT to the Unreal Engine 5.9 installation folder.'
}
$version = Get-Content -Raw -LiteralPath "$env:UE59_ROOT\Engine\Build\Build.version" | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 9) {
    throw "Expected UE 5.9 at $env:UE59_ROOT"
}
