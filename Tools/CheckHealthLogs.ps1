#Requires -Version 5.1
param([Parameter(Mandatory)][string]$LogDirectory)

$ErrorActionPreference = 'Stop'

function Read-SessionLog([string]$Name) {
    $log = Get-Content -LiteralPath (Join-Path $LogDirectory "$Name.log") -Raw
    if (!$log) { throw "$Name log is empty. See $LogDirectory" }
    if ($log -match 'Fatal error:|Ensure condition failed:|LogStalkerPlayer: Error:|LogNet: Error:|Accessed None|Divide by zero|Division by zero') {
        throw "$Name reported '$($Matches[0])'. See $LogDirectory"
    }
    return $log
}

$server = Read-SessionLog 'Server'
if ($server -notmatch 'Health test passed' -or [regex]::Matches($server, 'Death committed body=').Count -ne 1 -or
    $server -notmatch 'Death committed body=\S+ container=(?!None\b)\S+') {
    throw 'Expected a completed medicine scenario and exactly one server death.'
}

foreach ($index in 1, 2) {
    $name = "Client$index"
    $log = Read-SessionLog $name
    # Actor names are local to the process. Establish ownership independently in each client log.
    $owner = $null
    $bindings = @()
    foreach ($event in [regex]::Matches($log, 'Presentation (attached|detached) body=(\S+)([^\r\n]*)')) {
        $body = $event.Groups[2].Value
        if ($event.Groups[1].Value -eq 'attached') {
            if ($owner -or $event.Groups[3].Value -notmatch 'hud=1 inventory=1\b') {
                throw "$name has duplicate or incomplete HUD for $body."
            }
            $owner = $body
            $bindings += $body
        } else {
            if ($owner -ne $body) { throw "$name detached the wrong HUD for $body." }
            $owner = $null
        }
    }
    $bodies = @([regex]::Matches($log, 'Body ready body=(\S+)') | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique)
    if (!$owner -or $bodies.Count -ne 3 -or $owner -notin $bodies -or $bindings[0] -notin $bodies) {
        throw "$name must see both initial bodies, the replacement and exactly one active HUD."
    }
    if ($index -eq 1) {
        if ($bindings.Count -ne 3 -or $bindings[0] -ne $bindings[1] -or $bindings[0] -eq $owner) {
            throw "$name must reattach the injured body once, then switch to a different body."
        }
    } elseif ($bindings.Count -ne 1) {
        throw "$name unexpectedly changed its HUD."
    }

    $expected = if ($index -eq 1) { '98\.000' } else { '96\.500' }
    $prefix = 'Health replicated body=' + [regex]::Escape($bindings[0])
    if ($log -notmatch "$prefix hp=$expected\b" -or $log -notmatch "$prefix max=100\.000\b") {
        throw "$name did not receive the initial health and maximum for $($bindings[0])."
    }
    if ($index -eq 1) {
        $next = 'Health replicated body=' + [regex]::Escape($owner)
        if ($log -notmatch "$prefix hp=94\.000\b" -or $log -notmatch "$prefix hp=0\.000\b" -or
            $log -notmatch "$next hp=97\.250\b" -or $log -notmatch "$next max=100\.000\b") {
            throw "$name did not receive the injured, dead and replacement states."
        }
    }
    foreach ($update in [regex]::Matches($log, 'Health replicated body=(\S+)')) {
        if ($update.Groups[1].Value -notin $bindings) { throw "$name received another body's private attributes." }
    }

    $deaths = [regex]::Matches($log, 'Death replicated body=(\S+)')
    if ($deaths.Count -ne 1 -or $deaths[0].Groups[1].Value -notin $bodies -or
        (($deaths[0].Groups[1].Value -eq $bindings[0]) -ne ($index -eq 1))) {
        throw "$name did not receive exactly one death for the first player."
    }
    $notices = [regex]::Matches($log, 'Death notification victim=\d+ killer=\d+')
    if (($index -eq 1 -and ($notices.Count -ne 1 -or $notices[0].Value -ne 'Death notification victim=1 killer=0')) -or
        ($index -eq 2 -and $notices.Count -ne 0)) {
        throw "$name received the wrong death notification."
    }
}
Write-Host 'PASS: HUD reattached and replaced, private health notifications, one shared death and one victim notice.'
