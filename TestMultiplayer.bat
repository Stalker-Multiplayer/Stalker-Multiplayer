@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE59.bat" || exit /b 1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\LocalServer.ps1" -SmokeTest %*
exit /b %errorlevel%
