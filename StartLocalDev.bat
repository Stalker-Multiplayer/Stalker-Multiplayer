@echo off
setlocal DisableDelayedExpansion
set "MODE=Test"
set "FIRST=%~1"
if not defined FIRST goto launch
if "%FIRST:~0,1%"=="-" goto launch
set "MODE="
if /i "%FIRST%"=="Test" set "MODE=Test"
if /i "%FIRST%"=="DM" set "MODE=DM"
if /i "%FIRST%"=="BR" set "MODE=BR"
if not defined MODE (
    echo Usage: StartLocalDev.bat [Test^|DM^|BR] [extra client options]
    exit /b 1
)
shift

:launch
call "%~dp0FindUE427.bat" || exit /b 1
echo Check that Server_%MODE%.cfg is in the server SaveDirectory ^(default ../../Config^).
echo Example: "%~dp0GameFiles\ConfigExamples\Server_%MODE%.cfg"
start "" "%UE427_ROOT%\Engine\Binaries\Win64\UE4Editor.exe" "%~dp0StalkerMP.uproject" -server -NoSteam -log -Port=7778 -QueryPort=27017 -ServerConfig=Server_%MODE%.cfg || exit /b 1
timeout /t 3 /nobreak >nul
start "" "%UE427_ROOT%\Engine\Binaries\Win64\UE4Editor.exe" "%~dp0StalkerMP.uproject" 127.0.0.1:7778 -game -NoSteam -log %1 %2 %3 %4 %5 %6 %7 %8 %9
