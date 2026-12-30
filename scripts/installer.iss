#ifndef PackageDir
  #define PackageDir "..\out\stage"
#endif
#ifndef BuildVersion
  #error Run scripts/installer.ps1 to supply the build version and languages
#endif
[Setup]
AppId=DualinkHQ.Dualink
AppName=Dualink
AppVersion={#BuildVersion}
AppPublisher=DualinkHQ
AppPublisherURL=https://dualink.riyo.me/
AppSupportURL=https://github.com/DualinkHQ/Dualink/issues
AppUpdatesURL=https://github.com/DualinkHQ/Dualink/releases
DefaultDirName={localappdata}\Programs\Dualink
DefaultGroupName=Dualink
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist\release
OutputBaseFilename=Dualink-Setup
SetupIconFile=..\apps\desktop\dualink.ico
UninstallDisplayIcon={app}\bin\Dualink.exe
WizardStyle=modern
WizardImageFile=setup-cover.png
WizardSmallImageFile=..\apps\desktop\dualink.png
WizardSizePercent=112
Compression=lzma2
SolidCompression=yes
DisableWelcomePage=no
DisableDirPage=no
DisableProgramGroupPage=yes
DisableFinishedPage=yes
LanguageDetectionMethod=none
ShowLanguageDialog=yes
CloseApplications=no
RestartApplications=no
UsePreviousAppDir=no
Uninstallable=not IsPortable
CreateUninstallRegKey=not IsPortable
VersionInfoVersion={#BuildVersion}.0
AppMutex=Local\DualinkHQ.Dualink.Running

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "ja"; MessagesFile: "compiler:Languages\Japanese.isl"
Name: "ko"; MessagesFile: "compiler:Languages\Korean.isl"
Name: "zh"; MessagesFile: "{#LanguageDir}\ChineseSimplified.isl"
Name: "tw"; MessagesFile: "{#LanguageDir}\ChineseTraditional.isl"
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"

[Messages]
en.WelcomeLabel2=Install Dualink on this PC to view both 3DS screens or control your desktop from your handheld.%n%nWhen setup finishes, choose a language and how Dualink starts, closes and updates.
ja.WelcomeLabel2=PCと3DSを同じネットワークでつなぎます。%n%nインストール後に、表示言語、自動アップデート、自動起動、デスクトップアイコン、トレイへの格納を設定できます。
ko.WelcomeLabel2=같은 네트워크에서 PC와 3DS를 연결하세요.%n%n설치 후 언어, 업데이트, 자동 시작, 바로 가기 및 시스템 트레이 설정을 선택합니다.
zh.WelcomeLabel2=在同一网络上连接电脑与 3DS。%n%n安装后可设置语言、自动更新、开机启动、桌面快捷方式和系统托盘。
tw.WelcomeLabel2=在相同網路上連接電腦與 3DS。%n%n安裝後可設定語言、自動更新、開機啟動、桌面捷徑及系統匣。
fr.WelcomeLabel2=Affichez les deux écrans de votre 3DS sur ce PC ou contrôlez votre ordinateur depuis la console.%n%nAprès l’installation, vous pourrez choisir la langue, les mises à jour automatiques et les options de démarrage de Dualink.

[CustomMessages]
en.Licenses=Dualink Licenses
ja.Licenses=Dualink のライセンス
ko.Licenses=Dualink 라이선스
zh.Licenses=Dualink 许可证
tw.Licenses=Dualink 授權條款
fr.Licenses=Licences de Dualink

en.MissingInstall=Dualink is not installed in this folder.
ja.MissingInstall=このフォルダーに Dualink はインストールされていません。
ko.MissingInstall=이 폴더에 Dualink가 설치되어 있지 않습니다.
zh.MissingInstall=此文件夹中未安装 Dualink。
tw.MissingInstall=此資料夾中未安裝 Dualink。
fr.MissingInstall=Dualink n’est pas installé dans ce dossier.

[Files]
Source: "{#PackageDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Dualink"; Filename: "{app}\bin\Dualink.exe"; WorkingDir: "{app}\bin"; Check: not IsPortable
Name: "{group}\{cm:Licenses}"; Filename: "{app}\licenses"; Check: not IsPortable

[Run]
Filename: "{app}\bin\Dualink.exe"; Parameters: "--setup --lang={language}"; WorkingDir: "{app}\bin"; Flags: nowait skipifsilent; Check: not IsUpdate
Filename: "{app}\bin\Dualink.exe"; WorkingDir: "{app}\bin"; Flags: nowait; Check: Reopen

[UninstallRun]
Filename: "{app}\bin\Dualink.exe"; Parameters: "--remove-integrations"; Flags: runhidden waituntilterminated skipifdoesntexist

[Code]
function IsPortable: Boolean;
begin
  Result := ExpandConstant('{param:PORTABLE|0}') = '1';
end;

function IsUpdate: Boolean;
begin
  Result := ExpandConstant('{param:UPDATE|0}') = '1';
end;

function Reopen: Boolean;
begin
  Result := IsUpdate and (ExpandConstant('{param:REOPEN|0}') = '1');
end;

function InitializeSetup: Boolean;
var I: Integer;
begin
  Result := True;
  if IsUpdate then
  begin
    for I := 1 to 100 do
    begin
      if not CheckForMutexes('Local\DualinkHQ.Dualink.Running') then Exit;
      Sleep(150);
    end;
    Result := False;
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if IsUpdate and (not FileExists(ExpandConstant('{app}\bin\Dualink.exe')) or
                   not FileExists(ExpandConstant('{app}\bin\Qt6Core.dll'))) then
    Result := CustomMessage('MissingInstall');
end;

procedure InitializeWizard;
begin
  WizardForm.WelcomeLabel1.Font.Color := $0050391A;
  WizardForm.WelcomeLabel2.Font.Color := $00746045;
  WizardForm.PageNameLabel.Font.Color := $009C6B00;
  WizardForm.NextButton.Font.Style := [fsBold];
end;
