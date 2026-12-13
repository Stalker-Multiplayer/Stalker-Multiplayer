@echo off
setlocal
call "%~dp0FindUE58.bat" || exit /b 1
"%UE58_ROOT%\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe" -ProjectFiles -Project="%~dp0StalkerMP.uproject" -Game -Engine -VSCode -WaitMutex
exit /b %errorlevel%
