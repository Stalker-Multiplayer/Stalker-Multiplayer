#Requires -Version 5.1
# Keep arbitrary UE options unbound. PowerShell -File passes them through to UnrealEditor.exe.
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\..\FindUE59.ps1"

$role = if ($args.Count -gt 0) { $args[0] } else { '' }
$extra = @($args | Select-Object -Skip 1)

$root = (Resolve-Path "$PSScriptRoot\..\..").Path
$project = Join-Path $root 'StalkerMP.uproject'
$editor = Join-Path $env:UE59_ROOT 'Engine\Binaries\Win64\UnrealEditor.exe'
$common = @(
    '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
    '-log'
)

switch ($role) {
    'PreviewDevelop' {
        $roleArgs = @('/Game/Levels/DevelopLevel/Develop', '-game', '-PreviewMap', '-NoSteam') + $extra
    }
    'PreviewZaton' {
        $roleArgs = @('/Game/Levels/StalkerLevels/Level_Zaton/Zaton', '-game', '-PreviewMap', '-NoSteam') + $extra
    }
    'Client' {
        $positional = @($extra | Where-Object { $_ -notlike '-*' })
        $flags = @($extra | Where-Object { $_ -like '-*' })
        $roleArgs = $positional + @('-game') + $flags
    }
    'Server' {
        $roleArgs = @('-server', '-Port=7778', '-QueryPort=27017', '-ServerConfig=Server_Zone.cfg')
        if (!($extra -match '^-SettingsDir=')) {
            $roleArgs += "-SettingsDir=$(Join-Path $root 'GameFiles\ConfigExamples')"
        }
        $roleArgs += $extra
    }
    default {
        throw 'Usage: StartRole.ps1 <PreviewDevelop|PreviewZaton|Client|Server> [UE options]'
    }
}

$formattedArgs = foreach ($item in ($roleArgs + $common)) {
    if ($item -match '\s' -and $item -notmatch '"') {
        $item -replace '^([^=]+=)?(.*)$', '$1"$2"'
    } else {
        $item
    }
}

$argumentList = "`"$project`" " + ($formattedArgs -join ' ')
$process = Start-Process -FilePath $editor -ArgumentList $argumentList -PassThru
Write-Host "$role PID $($process.Id)"
try {
    $process.WaitForExit()
    exit $process.ExitCode
} finally {
    if ($process -and !$process.HasExited) {
        Stop-Process -InputObject $process -Force -ErrorAction SilentlyContinue
        $null = $process.WaitForExit(10000)
    }
}
