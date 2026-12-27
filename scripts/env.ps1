$ErrorActionPreference = "Stop"
if ($IsWindows -or $env:OS -eq 'Windows_NT') {
    if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
        $vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if (!$vs) { throw "Install MSVC with Desktop development with C++." }
        Import-Module "$vs\Common7\Tools\Microsoft.VisualStudio.DevShell.dll"
        Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments '-arch=x64 -host_arch=x64' | Out-Null
    }
    if (!$env:QT_ROOT_DIR) {
        foreach ($root in "$PSScriptRoot/../.work/Qt", "$env:SystemDrive/Qt"){
            if (Test-Path "$root/6.8.3/msvc2022_64/bin/Qt6Multimedia.dll") {
                $env:QT_ROOT_DIR = (Resolve-Path "$root/6.8.3/msvc2022_64").Path
                break
            }
        }
    }
    if ($env:QT_ROOT_DIR) {
        $env:Path = "$env:QT_ROOT_DIR\bin;$env:Path"
        $env:CMAKE_PREFIX_PATH = "$env:QT_ROOT_DIR"
    }
}
