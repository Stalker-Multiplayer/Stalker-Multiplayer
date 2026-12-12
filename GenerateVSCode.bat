@echo off
setlocal
call "%~dp0FindUE425.bat" || exit /b 1
"%UE425_ROOT%\Engine\Binaries\DotNET\UnrealBuildTool.exe" -ProjectFiles -Project="%~dp0StalkerMP.uproject" -Game -Engine -VSCode -WaitMutex
if errorlevel 1 exit /b %errorlevel%
rem UE 4.25 generates an empty defines array. Use the editor target's own macros.
set "CPP_CONFIG=%~dp0.vscode\c_cpp_properties.json"
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $config = Get-Content -LiteralPath $env:CPP_CONFIG -Raw | ConvertFrom-Json; $config.configurations[0] | Add-Member forcedInclude @('${workspaceFolder}/Intermediate/Build/Win64/UE4Editor/Development/StalkerMP/Definitions.StalkerMP.h') -Force; $config | ConvertTo-Json -Depth 10 | Set-Content -LiteralPath $env:CPP_CONFIG -Encoding UTF8"
exit /b %errorlevel%
