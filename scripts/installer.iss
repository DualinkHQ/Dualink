#ifndef PackageDir
  #define PackageDir "..\out\stage"
#endif
[Setup]
AppId=DualinkHQ.Dualink
AppName=Dualink
AppVersion=0.1.0-alpha.1
AppPublisher=DualinkHQ
AppPublisherURL=https://dualinkhq.github.io/Website/
AppSupportURL=https://github.com/DualinkHQ/Dualink/issues
AppUpdatesURL=https://github.com/DualinkHQ/Dualink/releases
DefaultDirName={localappdata}\Programs\Dualink
DefaultGroupName=Dualink
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=Dualink-0.1.0-alpha.1-windows-x64-setup
SetupIconFile=..\apps\desktop\dualink.ico
UninstallDisplayIcon={app}\bin\Dualink.exe
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
DisableWelcomePage=no
AllowNoIcons=yes
CloseApplications=no
RestartApplications=no
UsePreviousAppDir=no
VersionInfoVersion=0.1.0.1

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "ja"; MessagesFile: "compiler:Languages\Japanese.isl"

[Files]
Source: "{#PackageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Dualink"; Filename: "{app}\bin\Dualink.exe"; WorkingDir: "{app}\bin"
Name: "{group}\Dualink Licenses"; Filename: "{app}\licenses"

[Run]
Filename: "{app}\bin\Dualink.exe"; Description: "{cm:LaunchProgram,Dualink}"; Flags: nowait postinstall skipifsilent unchecked
