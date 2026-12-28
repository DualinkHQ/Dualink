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
$version = [regex]::Match((Get-Content "$PSScriptRoot/../libs/protocol/version.hpp" -Raw),'DUALINK_VERSION "(\d+\.\d+\.\d+)"').Groups[1].Value
if (!$version) {throw "Missing version"}
$languageDir = (New-Item -Type Directory -Path "$PSScriptRoot/../out/inno-languages" -Force).FullName
$hashes = @{
    ChineseSimplified = 'E0B0B350E2245F3C5E65586DFE43D574F6E7F06F2261149ABA284954B3FC9A8D'
    ChineseTraditional = '368A84923B6AF835D89BA36E04D1E6A667B2B6AFD25F09F243703B337018F6AB'
}
foreach($lang in $hashes.Keys){
    $file = Join-Path $languageDir "$lang.isl"
    if (!(Test-Path -LiteralPath $file)){
        Invoke-WebRequest "https://raw.githubusercontent.com/jrsoftware/issrc/c4f8608771f9b4eb3dc8735a42daaad8ba5341eb/Files/Languages/$lang.isl" -OutFile $file
    }
    if ((Get-FileHash -LiteralPath $file).Hash -ne $hashes[$lang]) {throw "Wrong checksum for $lang"}
}
& $Compiler /Q "/DPackageDir=$dir" "/DLanguageDir=$languageDir" "/DBuildVersion=$version" "$PSScriptRoot/installer.iss"
if ($LASTEXITCODE) { throw "Inno Setup failed" }
