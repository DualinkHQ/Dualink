#Requires -Version 7.2
# Create the release key once, then sign the three fixed assets off-line.
[CmdletBinding()]
param(
    [switch]$Initialize,
    [string]$Directory = "$PSScriptRoot/../dist/release",
    [string]$KeyFile = "$env:LOCALAPPDATA/DualinkHQ/ReleaseSigning/key.dpapi"
)
$ErrorActionPreference = 'Stop'
$publicHeader = "$PSScriptRoot/../libs/protocol/release_key.hpp"
$algorithm = [System.Security.Cryptography.ECDsa]::Create([System.Security.Cryptography.ECCurve+NamedCurves]::nistP256)
$scope = [System.Security.Cryptography.DataProtectionScope]::CurrentUser
try {
    if ($Initialize) {
        if ((Test-Path -LiteralPath $KeyFile) -or (Test-Path -LiteralPath $publicHeader)) {
            throw "Refusing to replace an existing update key."
        }
        New-Item -ItemType Directory -Force (Split-Path -Parent $KeyFile) | Out-Null
        $secret = $algorithm.ExportPkcs8PrivateKey()
        try {
            $protected = [System.Security.Cryptography.ProtectedData]::Protect($secret,$null,$scope)
            [IO.File]::WriteAllBytes($KeyFile,$protected)
        } finally { [Array]::Clear($secret) }
    } else {
        $secret = [System.Security.Cryptography.ProtectedData]::Unprotect([IO.File]::ReadAllBytes($KeyFile),$null,$scope)
        try {
            $used=0
            $algorithm.ImportPkcs8PrivateKey($secret,[ref]$used)
        } finally { [Array]::Clear($secret) }
    }
    $point = $algorithm.ExportParameters($false).Q
    $public = [Convert]::ToHexString([byte[]](@(4)+$point.X+$point.Y))
    $header = "#pragma once`n// Public ECDSA P-256 verification key. Never ship the private key.`nnamespace dl::release { inline constexpr char publicKey[] = `"$public`"; }"
    if ($Initialize) {
        [IO.File]::WriteAllText($publicHeader, $header+"`n")
        Write-Host "Verification key initialized. Keep the signing account and protected key safe."
        return
    }
    if ([IO.File]::ReadAllText($publicHeader).Trim() -cne $header) { throw "Wrong signing key" }
    $version = [regex]::Match([IO.File]::ReadAllText("$PSScriptRoot/../libs/protocol/version.hpp"),'DUALINK_VERSION "(\d+\.\d+\.\d+)"').Groups[1].Value
    if (!$version) {throw "No release version"}
    $bytes = [Collections.Generic.List[byte]]::new()
    $bytes.AddRange([Text.Encoding]::ASCII.GetBytes('DLU1'))
    $bytes.AddRange([byte[]]$version.Split('.'))
    $bytes.Add(0)
    foreach ($name in 'Dualink-Setup.exe','Dualink.cia','Dualink.3dsx') {
        $file=Get-Item -LiteralPath (Join-Path $Directory $name)
        if ($file.Length -lt 1024 -or $file.Length -gt $(if ($name -like '*.exe'){160MB}else{12MB})) {throw "Unexpected size of $name"}
        $bytes.AddRange([BitConverter]::GetBytes([Net.IPAddress]::HostToNetworkOrder([int]$file.Length)))
        $bytes.AddRange([Convert]::FromHexString((Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash))
    }
    $signature=$algorithm.SignData($bytes.ToArray(),[System.Security.Cryptography.HashAlgorithmName]::SHA256,[System.Security.Cryptography.DSASignatureFormat]::IeeeP1363FixedFieldConcatenation)
    $bytes.AddRange($signature)
    [IO.File]::WriteAllBytes((Join-Path (Resolve-Path $Directory).Path 'Dualink.update'),$bytes.ToArray())
    Write-Host "Signed v$version in $Directory. Nothing was uploaded."
} finally { $algorithm.Dispose() }
