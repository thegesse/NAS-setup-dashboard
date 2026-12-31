$ErrorActionPreference = 'Stop'

$projectRoot = $PSScriptRoot
$msysRoot = if ($env:MSYS2_ROOT) { $env:MSYS2_ROOT } else { 'C:\msys64' }
$bashPath = Join-Path $msysRoot 'usr\bin\bash.exe'
$hostSetupScript = Join-Path $projectRoot 'configure-local-host-windows.ps1'

if (-not (Test-Path -LiteralPath $bashPath -PathType Leaf)) {
    throw "MSYS2 UCRT64 was not found at $msysRoot. Install MSYS2 and the UCRT64 packages listed in README.md. Set MSYS2_ROOT if it is installed elsewhere."
}

foreach ($commandName in @('node', 'npm')) {
    if (-not (Get-Command $commandName -ErrorAction SilentlyContinue)) {
        throw "Missing prerequisite: $commandName. Install Node.js 22.12 or newer, then run this installer again."
    }
}

$nodeVersion = (& node -p 'process.versions.node').Trim()
$nodeParts = $nodeVersion.Split('.') | ForEach-Object { [int]$_ }
if ($nodeParts[0] -lt 22 -or ($nodeParts[0] -eq 22 -and $nodeParts[1] -lt 12)) {
    throw "Node.js 22.12 or newer is required; found $nodeVersion."
}

$env:MSYSTEM = 'UCRT64'
$env:CHERE_INVOKING = 'yes'
$packageCheck = 'command -v gcc >/dev/null && command -v make >/dev/null && command -v pkg-config >/dev/null && pkg-config --exists libmicrohttpd libcjson libcurl'
& $bashPath -lc $packageCheck
if ($LASTEXITCODE -ne 0) {
    throw 'MSYS2 is missing required C packages. Install the UCRT64 packages listed in README.md, then run this installer again.'
}

$portListeners = @(Get-NetTCPConnection -State Listen -LocalPort 80 -ErrorAction SilentlyContinue)
if ($portListeners.Count -gt 0) {
    $processIds = ($portListeners | Select-Object -ExpandProperty OwningProcess -Unique) -join ', '
    throw "Port 80 is already in use by process ID(s) $processIds. Stop that service, then rerun this installer."
}

$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = [Security.Principal.WindowsPrincipal]::new($identity)
$isAdministrator = $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if ($isAdministrator) {
    throw 'Run this installer from a normal, non-Administrator PowerShell window. It will request elevation only to update the hosts file.'
}

$shellPath = (Get-Process -Id $PID).Path
$hostSetupArguments = "-NoProfile -ExecutionPolicy Bypass -File `"$hostSetupScript`""
$hostSetupProcess = Start-Process -FilePath $shellPath -Verb RunAs -Wait -PassThru -ArgumentList $hostSetupArguments
if ($hostSetupProcess.ExitCode -ne 0) {
    throw 'Could not configure crow-server-setup.local in the Windows hosts file.'
}

$env:CROW_PROJECT_ROOT = $projectRoot
$bashCommand = 'project_root=$(cygpath -u "$CROW_PROJECT_ROOT") && cd "$project_root" && npm ci --prefix Ui/server-guide-ui && make OS=Windows_NT run'
Write-Output 'Starting Crow Server Setup at http://crow-server-setup.local'
& $bashPath -lc $bashCommand
if ($LASTEXITCODE -ne 0) {
    throw "Dashboard installer exited with code $LASTEXITCODE."
}
