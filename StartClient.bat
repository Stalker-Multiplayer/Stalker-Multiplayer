@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE58.bat" || exit /b 1
start "" "%UE58_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0StalkerMP.uproject" -game -log %*
