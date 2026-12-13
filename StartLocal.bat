@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE427.bat" || exit /b 1
rem Preserve UE options such as -ResX=1280. Batch positional parameters split at '='.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\StartLocal.ps1" %*
exit /b %errorlevel%
