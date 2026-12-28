#Requires -Version 7.2
# Build and verify a local release. Publishing is a separate maintainer action.
[CmdletBinding()]
param([string]$Distro='Ubuntu-24.04')
$ErrorActionPreference='Stop'
Push-Location "$PSScriptRoot/.."
try {
    & ./scripts/build.ps1
    & ./scripts/check.ps1
    & ./apps/3ds/build.ps1 -Distro $Distro
    & ./scripts/package.ps1
    & ./scripts/installer.ps1
    Copy-Item -LiteralPath apps/3ds/build/Dualink.cia,apps/3ds/build/Dualink.3dsx -Destination dist/release
    & ./scripts/sign-release.ps1
    . ./scripts/env.ps1
    & ./out/pc/release_check.exe dist/release
    if($LASTEXITCODE){throw "Release verification failed with code $LASTEXITCODE"}
    Write-Host 'Verified local release in dist/release'
} finally { Pop-Location }
