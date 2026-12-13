@echo off
rem Called by the project scripts. An explicit override takes precedence.
if defined UE58_ROOT goto validate
for /f "tokens=2,*" %%A in ('reg query "HKCU\Software\Epic Games\Unreal Engine\Builds" /v 5.8 2^>nul') do set "UE58_ROOT=%%B"
if defined UE58_ROOT goto validate
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\5.8" /v InstalledDirectory 2^>nul') do set "UE58_ROOT=%%B"

:validate
if not defined UE58_ROOT goto missing
if not exist "%UE58_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" goto missing
rem UnrealEditor.exe has the same name in every UE installation.
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $v = Get-Content -Raw -LiteralPath (Join-Path $env:UE58_ROOT 'Engine\Build\Build.version') | ConvertFrom-Json; if ($v.MajorVersion -ne 5 -or $v.MinorVersion -ne 8 -or $v.PatchVersion -ne 4) { exit 1 }"
if not errorlevel 1 exit /b 0

:missing
echo Set UE58_ROOT to the Unreal Engine 5.8.4 installation folder. Current value: "%UE58_ROOT%" 1>&2
exit /b 1
