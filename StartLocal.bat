@echo off
setlocal DisableDelayedExpansion
set "MAP="
if "%~1"=="" set "MAP=StalkerLevels/Level_Bar/Bar"
if /i "%~1"=="Bar" set "MAP=StalkerLevels/Level_Bar/Bar"
if /i "%~1"=="Zaton" set "MAP=StalkerLevels/Level_Zaton/Zaton"
if /i "%~1"=="Develop" set "MAP=DevelopLevel/Develop"
if not defined MAP (
    echo Usage: StartLocal.bat [Bar^|Zaton^|Develop] [UE4 options]
    exit /b 1
)
if not exist "%~dp0Content/Levels/%MAP%.umap" (
    echo Missing Content/Levels/%MAP%.umap. Check your checkout and run git lfs pull.
    exit /b 1
)
rem SHIFT does not change %%*. Strip the map and preserve quoted UE options.
set "OPTIONS=%*"
if not "%~1"=="" set "OPTIONS=%OPTIONS:* =%"
if "%~2"=="" set "OPTIONS="
call "%~dp0FindUE427.bat" || exit /b 1
start "" "%UE427_ROOT%\Engine\Binaries\Win64\UE4Editor.exe" "%~dp0StalkerMP.uproject" "/Game/Levels/%MAP%?game=/Game/GameModes/Test/Logic/TestGameModeBP.TestGameModeBP_C" -game -NoSteam -log %OPTIONS%
