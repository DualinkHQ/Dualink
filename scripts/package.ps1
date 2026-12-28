param([string]$Destination = "$PSScriptRoot/../out/stage")
$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/.."
. "$PSScriptRoot/env.ps1"
cmake --install out/pc --prefix $Destination
if ($LASTEXITCODE) { throw "Install failed" }
$previous = @($env:Path,$env:QT_PLUGIN_PATH,$env:QML_IMPORT_PATH)
try {
    $env:QT_PLUGIN_PATH = ''
    $env:QML_IMPORT_PATH = ''
    $env:Path = "$env:WINDIR\system32;$env:WINDIR"
    $exe = Join-Path $Destination 'bin/Dualink.exe'
    $review = 'out/review-' + [guid]::NewGuid().ToString('N')
    $probe = Start-Process -FilePath $exe -ArgumentList '--review',$review -WindowStyle Hidden -PassThru
    if (!$probe.WaitForExit(120000) -or $probe.ExitCode -ne 0 -or !(Test-Path "$review/viewer-en.png")) { throw "Installed app check failed" }
} finally {
    $env:Path,$env:QT_PLUGIN_PATH,$env:QML_IMPORT_PATH = $previous
}
New-Item -ItemType Directory -Force dist | Out-Null
$version = [regex]::Match((Get-Content "$PSScriptRoot/../libs/protocol/version.hpp" -Raw),'DUALINK_VERSION "(\d+\.\d+\.\d+)"').Groups[1].Value
$name = "Dualink-$version-windows-x64.zip"
Compress-Archive -Path "$Destination/*" -DestinationPath "dist/$name" -Force
"$((Get-FileHash "dist/$name").Hash.ToLower())  $name" | Set-Content "dist/$name.sha256" -Encoding ascii
