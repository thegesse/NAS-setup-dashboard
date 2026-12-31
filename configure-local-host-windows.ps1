$ErrorActionPreference = 'Stop'

function Show-StartInstructions {
    Write-Output ''
    Write-Output 'After this script finishes, open a normal terminal at the project root and run:'
    Write-Output '  make run'
    Write-Output 'Then open http://crow-server-setup.local'
}

$hostname = 'crow-server-setup.local'
$hostsFile = Join-Path $env:SystemRoot 'System32\drivers\etc\hosts'
$principal = [Security.Principal.WindowsPrincipal]::new(
    [Security.Principal.WindowsIdentity]::GetCurrent()
)

if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw 'Run this script from an Administrator PowerShell window to update the hosts file.'
}

$lines = Get-Content -LiteralPath $hostsFile
$tokenPattern = '(?i)(?:^|\s)' + [regex]::Escape($hostname) + '(?:\s|$)'
$loopbackEntry = $lines | Where-Object {
    $_ -notmatch '^\s*#' -and $_ -match '^\s*127\.0\.0\.1\s+' -and $_ -match $tokenPattern
}

if ($loopbackEntry) {
    Write-Output "$hostname is already mapped to 127.0.0.1."
    Show-StartInstructions
    exit 0
}

$conflictingEntry = $lines | Where-Object {
    $_ -notmatch '^\s*#' -and $_ -match $tokenPattern
}
if ($conflictingEntry) {
    throw "$hostname already appears in the hosts file with another address; resolve that entry first."
}

Add-Content -LiteralPath $hostsFile -Encoding ASCII -Value "`r`n127.0.0.1 $hostname"
Write-Output "Mapped $hostname to 127.0.0.1."
Show-StartInstructions
