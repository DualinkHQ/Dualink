$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/.."
. "$PSScriptRoot/env.ps1"
ctest --preset desktop
if ($LASTEXITCODE) { throw "CTest failed" }
cmake --build --preset desktop --target all_qmllint -j 2
if ($LASTEXITCODE) { throw "Qt Quick lint failed" }
