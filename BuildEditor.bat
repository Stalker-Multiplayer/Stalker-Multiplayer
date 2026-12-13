@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE427.bat" || exit /b 1
call "%UE427_ROOT%\Engine\Build\BatchFiles\Build.bat" StalkerMPEditor Win64 Development -Project="%~dp0StalkerMP.uproject" -WaitMutex
exit /b %errorlevel%
