@echo off
setlocal DisableDelayedExpansion
call "%~dp0FindUE58.bat" || exit /b 1
call "%~dp0BuildEditor.bat" || exit /b 1

set "EDITOR_CMD=%UE58_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
set "PROJECT=%~dp0StalkerMP.uproject"
set "HEALTH_RUN=%~dp0Saved\Logs\Health-%RANDOM%-%RANDOM%"
mkdir "%HEALTH_RUN%" || exit /b 1
echo Health reports: "%HEALTH_RUN%"

"%EDITOR_CMD%" "%PROJECT%" -run=CompileAllBlueprints -IgnoreFolder=/Engine -unattended -NoSteam -NullRHI -abslog="%HEALTH_RUN%\Blueprints.log" || exit /b 1
"%EDITOR_CMD%" "%PROJECT%" -ExecCmds="Automation RunTests StalkerMP" -TestExit="Automation Test Queue Empty" -ReportExportPath="%HEALTH_RUN%\Automation" -unattended -NoSteam -NullRHI -NoSound -abslog="%HEALTH_RUN%\Automation.log" || exit /b 1
powershell.exe -NoProfile -Command "$ErrorActionPreference='Stop'; $r=Get-Content -Raw -LiteralPath (Join-Path $env:HEALTH_RUN 'Automation\index.json') | ConvertFrom-Json; if ($r.failed -or !($r.tests | Where-Object { $_.fullTestPath -eq 'StalkerMP.Health.InstantEffects' -and $_.state -eq 'Success' })) { throw 'Check the StalkerMP automation report.' }" || exit /b 1

call "%~dp0TestMultiplayer.bat" -Health -Map Develop || exit /b 1
call "%~dp0TestMultiplayer.bat" -Health -Map Zaton || exit /b 1
exit /b 0
