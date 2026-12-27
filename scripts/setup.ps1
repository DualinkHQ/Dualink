$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/.."
. "$PSScriptRoot/env.ps1"
if (!$env:QT_ROOT_DIR) {
    python -m pip install --user aqtinstall==3.3.0
    if ($LASTEXITCODE) {throw "aqtinstall unavailable"}
    python -m aqt install-qt windows desktop 6.8.3 win64_msvc2022_64 --outputdir .work/Qt --modules qtmultimedia qtshadertools
    if ($LASTEXITCODE) {throw "Qt installation failed"}
    . "$PSScriptRoot/env.ps1"
}
cmake --preset desktop
if ($LASTEXITCODE) {throw "Configure failed"}
