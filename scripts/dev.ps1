& "$PSScriptRoot/build.ps1"
. "$PSScriptRoot/env.ps1"
Start-Process -FilePath (Resolve-Path "$PSScriptRoot/../out/pc/Dualink.exe")
