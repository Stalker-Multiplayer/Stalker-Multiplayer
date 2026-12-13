@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE58.bat" || exit /b 1
rem Packaging helpers can start Zen before loading the project's editor settings.
set "UE-LocalDataCachePath=%~dp0DerivedDataCache"
set "UE-ZenDataPath=%~dp0DerivedDataCache\Zen"
rem Keep the navigation override out of editor sessions and dedicated server cooks.
call "%UE58_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun ^
    -project="%~dp0StalkerMP.uproject" -noP4 -unattended -utf8output ^
    -platform=Win64 -clientconfig=Development -build -cook -stage -pak ^
    -AdditionalCookerOptions="-CustomConfig=WindowsGame"
exit /b %errorlevel%
