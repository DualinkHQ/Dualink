param([string]$Destination = "$PSScriptRoot/../out/stage")
$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot/.."
. "$PSScriptRoot/env.ps1"
cmake --install out/pc --prefix $Destination
if ($LASTEXITCODE) { throw "Install failed" }
$env:QT_PLUGIN_PATH = ''
$env:QML_IMPORT_PATH = ''
$env:Path = "$env:WINDIR\system32;$env:WINDIR"
$exe = Join-Path $Destination 'bin/Dualink.exe'
$probe = Start-Process -FilePath $exe -ArgumentList '--review','out/review' -WindowStyle Hidden -PassThru
if (!$probe.WaitForExit(80000) -or $probe.ExitCode -ne 0 -or !(Test-Path 'out/review/viewer-en.png')) { throw "Installed app check failed" }
New-Item -ItemType Directory -Force dist | Out-Null
$name = 'Dualink-0.1.0-alpha.1-windows-x64.zip'
Compress-Archive -Path "$Destination/*" -DestinationPath "dist/$name" -Force
"$((Get-FileHash "dist/$name").Hash.ToLower())  $name" | Set-Content "dist/$name.sha256" -Encoding ascii
