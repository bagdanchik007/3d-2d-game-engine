param([string]$Demo = 'editor')
$ErrorActionPreference = 'Stop'
$exe = Join-Path $PSScriptRoot 'Sandbox.exe'
if (-not (Test-Path -LiteralPath $exe)) { throw 'Sandbox.exe fehlt. Bitte build.ps1 ausführen.' }
Push-Location $PSScriptRoot
try {
    if ($Demo -eq 'editor') { & $exe } else { & $exe $Demo }
} finally { Pop-Location }
