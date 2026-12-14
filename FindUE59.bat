@echo off
rem Called by the project scripts. An explicit override takes precedence.
if defined UE59_ROOT goto validate
for /f "tokens=2,*" %%A in ('reg query "HKCU\Software\Epic Games\Unreal Engine\Builds" /v 5.9 2^>nul') do set "UE59_ROOT=%%B"
if defined UE59_ROOT goto validate
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.9" /v InstalledDirectory 2^>nul') do set "UE59_ROOT=%%B"

:validate
if not defined UE59_ROOT goto missing
if not exist "%UE59_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" goto missing
rem UnrealEditor.exe has the same name in every UE installation.
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $v = Get-Content -Raw -LiteralPath (Join-Path $env:UE59_ROOT 'Engine\Build\Build.version') | ConvertFrom-Json; if ($v.MajorVersion -ne 5 -or $v.MinorVersion -ne 9) { exit 1 }"
if not errorlevel 1 exit /b 0

:missing
echo Set UE59_ROOT to the Unreal Engine 5.9 installation folder. Current value: "%UE59_ROOT%" 1>&2
exit /b 1
