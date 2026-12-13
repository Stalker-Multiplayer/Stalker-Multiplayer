@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE58.bat" || exit /b 1
rem FParse uses the first -SettingsDir, so an explicit directory takes precedence.
start "" "%UE58_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0StalkerMP.uproject" -server -log -Port=7778 -QueryPort=27017 -ServerConfig=Server_Zone.cfg %* -SettingsDir="%~dp0GameFiles\ConfigExamples"
