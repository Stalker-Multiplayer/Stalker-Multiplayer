@echo off
rem Called by the project scripts. An explicit override takes precedence.
if defined UE427_ROOT goto validate
for /f "tokens=2,*" %%A in ('reg query "HKCU\Software\Epic Games\Unreal Engine\Builds" /v 4.27 2^>nul') do set "UE427_ROOT=%%B"
if defined UE427_ROOT goto validate
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\4.27" /v InstalledDirectory 2^>nul') do set "UE427_ROOT=%%B"

:validate
if not defined UE427_ROOT goto missing
if not exist "%UE427_ROOT%\Engine\Binaries\Win64\UE4Editor.exe" goto missing
rem UE4Editor.exe has the same name in every UE4 installation.
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $v = Get-Content -Raw -LiteralPath (Join-Path $env:UE427_ROOT 'Engine\Build\Build.version') | ConvertFrom-Json; if ($v.MajorVersion -ne 4 -or $v.MinorVersion -ne 27 -or $v.PatchVersion -lt 2) { exit 1 }"
if not errorlevel 1 exit /b 0

:missing
echo Set UE427_ROOT to the Unreal Engine 4.27.2 installation folder. Current value: "%UE427_ROOT%" 1>&2
exit /b 1
