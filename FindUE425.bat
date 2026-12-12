@echo off
rem Called by the project launchers. UE425_ROOT can override the registered install.
if defined UE425_ROOT goto validate
for /f "tokens=2,*" %%A in ('reg query "HKCU\Software\Epic Games\Unreal Engine\Builds" /v 4.25 2^>nul') do set "UE425_ROOT=%%B"
if defined UE425_ROOT goto validate
for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\4.25" /v InstalledDirectory 2^>nul') do set "UE425_ROOT=%%B"
:validate
if defined UE425_ROOT if exist "%UE425_ROOT%\Engine\Binaries\Win64\UE4Editor.exe" exit /b 0
echo Set UE425_ROOT to the Unreal Engine 4.25 installation folder.
exit /b 1
