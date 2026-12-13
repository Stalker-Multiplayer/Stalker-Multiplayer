@echo off
setlocal DisableDelayedExpansion
set "MAP=Develop"
set "FIRST=%~1"
if not defined FIRST goto launch
if "%FIRST:~0,1%"=="-" goto launch
set "MAP="
if /i "%FIRST%"=="Develop" set "MAP=Develop"
if /i "%FIRST%"=="Zaton" set "MAP=Zaton"
if not defined MAP (
    echo Usage: StartLocalDev.bat [Develop^|Zaton] [extra client options]
    exit /b 1
)
shift

:launch
call "%~dp0FindUE427.bat" || exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\LocalServer.ps1" -Map %MAP% || exit /b 1
start "" "%UE427_ROOT%\Engine\Binaries\Win64\UE4Editor.exe" "%~dp0StalkerMP.uproject" 127.0.0.1:7778 -game -NoSteam -log %1 %2 %3 %4 %5 %6 %7 %8 %9
