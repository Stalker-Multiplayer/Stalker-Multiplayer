@echo off
setlocal DisableDelayedExpansion
set "MAP="
if "%~1"=="" set "MAP=DevelopLevel/Develop"
if /i "%~1"=="Zaton" set "MAP=StalkerLevels/Level_Zaton/Zaton"
if /i "%~1"=="Develop" set "MAP=DevelopLevel/Develop"
if not defined MAP (
    echo Usage: PreviewMap.bat [Develop^|Zaton] [UE options]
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
call "%~dp0FindUE59.bat" || exit /b 1
start "" "%UE59_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0StalkerMP.uproject" "/Game/Levels/%MAP%" -game -PreviewMap -NoSteam -ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False -log %OPTIONS%
