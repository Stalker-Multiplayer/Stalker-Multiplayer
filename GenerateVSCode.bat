@echo off
setlocal
call "%~dp0FindUE427.bat" || exit /b 1
"%UE427_ROOT%\Engine\Binaries\DotNET\UnrealBuildTool.exe" -ProjectFiles -Project="%~dp0StalkerMP.uproject" -Game -Engine -VSCode -WaitMutex
exit /b %errorlevel%
