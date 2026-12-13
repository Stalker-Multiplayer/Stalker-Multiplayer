@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE425.bat" || exit /b 1
start "" "%UE425_ROOT%\Engine\Binaries\Win64\UE4Editor.exe" "%~dp0StalkerMP.uproject" -game -log %*
