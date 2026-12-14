@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE59.bat" || exit /b 1
call "%UE59_ROOT%\Engine\Build\BatchFiles\Build.bat" StalkerMPEditor Win64 Development -Project="%~dp0StalkerMP.uproject" -WaitMutex
exit /b %errorlevel%
