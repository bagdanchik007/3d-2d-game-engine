$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $msys = 'C:\msys64\ucrt64\bin'
    if (Test-Path -LiteralPath "$msys\cmake.exe") { $env:PATH = "$msys;$env:PATH" }
    $options = @('-S', 'GameEngine', '-B', 'build/portfolio', '-DCMAKE_BUILD_TYPE=Release', '-DENGINE_BUILD_BENCHMARKS=OFF')
    if (-not (Test-Path -LiteralPath 'build/portfolio/CMakeCache.txt') -and
        (Get-Command ninja -ErrorAction SilentlyContinue) -and (Get-Command g++ -ErrorAction SilentlyContinue)) {
        $options += @('-G', 'Ninja')
    }
    & cmake @options
    if ($LASTEXITCODE -ne 0) { throw 'CMake-Konfiguration fehlgeschlagen.' }
    & cmake --build build/portfolio --config Release --parallel 4
    if ($LASTEXITCODE -ne 0) { throw 'Build fehlgeschlagen.' }
    & ctest --test-dir build/portfolio -C Release --output-on-failure
    if ($LASTEXITCODE -ne 0) { throw 'Tests fehlgeschlagen.' }
    $exe = @('build/portfolio/bin/Release/Sandbox.exe', 'build/portfolio/bin/Sandbox.exe') |
        Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if (-not $exe) { throw 'Sandbox.exe wurde nicht gefunden.' }
    Copy-Item -LiteralPath $exe -Destination (Join-Path $PSScriptRoot 'Sandbox.exe') -Force
    Write-Host 'Sandbox.exe im Projektordner aktualisiert.'
} finally { Pop-Location }
