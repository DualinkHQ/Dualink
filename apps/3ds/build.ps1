# SPDX-License-Identifier: GPL-2.0-only
[CmdletBinding()]
param (
    [string]$Distro = "Ubuntu-24.04",
    [ValidateRange(1, 8)][int]$Jobs = 2
)
$ErrorActionPreference = "Stop"
Push-Location -LiteralPath $PSScriptRoot
try {
    & wsl.exe -d $Distro -- bash tools/wsl-build.sh $Jobs
    if ($LASTEXITCODE -ne 0) { throw "3DS build failed with exit code $LASTEXITCODE" }
    Get-FileHash -Algorithm SHA256 -LiteralPath 'build/Dualink.3dsx', 'build/Dualink.cia',
        'build/direct/Dualink.3dsx', 'build/direct/Dualink.cia'
}
finally {
    Pop-Location
}
