@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE427.bat" || exit /b 1
start "" "%UE427_ROOT%\Engine\Binaries\Win64\UE4Editor.exe" "%~dp0StalkerMP.uproject" -server -log -Port=7778 -QueryPort=27017 -ServerConfig=Server_Test.cfg %*
