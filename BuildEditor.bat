@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE58.bat" || exit /b 1
call "%UE58_ROOT%\Engine\Build\BatchFiles\Build.bat" StalkerMPEditor Win64 Development -Project="%~dp0StalkerMP.uproject" -WaitMutex
exit /b %errorlevel%
