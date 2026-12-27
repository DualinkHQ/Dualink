param (
    [string]$Stage = "$PSScriptRoot/../out/stage",
    [string]$Compiler = "$env:LOCALAPPDATA/Programs/Inno Setup 6/ISCC.exe"
)
$ErrorActionPreference = "Stop"
if (!(Test-Path -LiteralPath $Compiler)) {
    $Compiler = (Get-Command ISCC.exe -ErrorAction Stop).Source
}
$dir = (Resolve-Path -LiteralPath $Stage).Path
foreach ($path in 'bin/Dualink.exe','bin/Qt6Quick.dll','plugins/platforms/qwindows.dll','licenses/Qt/README.md') {
    if (!(Test-Path -LiteralPath (Join-Path $dir $path))) { throw "Missing $path in distribution" }
}
& $Compiler /Q "/DPackageDir=$dir" "$PSScriptRoot/installer.iss"
if ($LASTEXITCODE) { throw "Inno Setup failed" }
