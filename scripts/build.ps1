$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/.."
. "$PSScriptRoot/env.ps1"
cmake --preset desktop
if ($LASTEXITCODE) { throw "Configure failed" }
cmake --build --preset desktop -j 3
if ($LASTEXITCODE) { throw "Build failed" }
