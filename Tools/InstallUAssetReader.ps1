#Requires -Version 5.1
$ErrorActionPreference = 'Stop'

$version = 'v0.5.0'
$package = "uasset-$version-x86_64-pc-windows-msvc"
$url = "https://github.com/tera8m4/rust-uasset/releases/download/$version/$package.zip"
$zipHash = 'f28283923a0b7e4adc3b18aa4b7bf436d0c508b4cd2dac198fd4a2a5bd4f10b7'
$exeHash = '36caab0adb222410ee1b617f13bfd8a3529dc550395fe9928e6ad90dfb9310ab'
$tools = Join-Path (Split-Path -Parent $PSScriptRoot) 'Saved\Tools'
$target = Join-Path $tools 'uasset.exe'

if ((Test-Path -LiteralPath $target -PathType Leaf) -and
    (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -eq $exeHash) {
    Write-Output "Verified rust-uasset $version at $target"
    return
}

# Stage on the same volume so a failed download or extraction leaves the old reader intact.
$stage = Join-Path $tools ([Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $stage -Force | Out-Null
try {
    $archive = Join-Path $stage "$package.zip"
    Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $archive -TimeoutSec 90
    if ((Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash -ne $zipHash) {
        throw "SHA-256 mismatch for $package.zip"
    }

    Expand-Archive -LiteralPath $archive -DestinationPath $stage
    $reader = Join-Path $stage "$package\uasset.exe"
    if ((Get-FileHash -LiteralPath $reader -Algorithm SHA256).Hash -ne $exeHash) {
        throw 'SHA-256 mismatch for uasset.exe'
    }

    if (Test-Path -LiteralPath $target -PathType Leaf) {
        [IO.File]::Replace($reader, $target, (Join-Path $stage 'previous.exe'))
    } else {
        [IO.File]::Move($reader, $target)
    }
    Write-Output "Installed rust-uasset $version at $target"
} finally {
    Remove-Item -LiteralPath $stage -Recurse -Force
}
