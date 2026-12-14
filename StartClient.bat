@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE59.bat" || exit /b 1
start "" "%UE59_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0StalkerMP.uproject" -game -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False -log %*
