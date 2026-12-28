# Windows setup / Windows版のインストール

[Download Dualink](https://dualink.riyo.me/download/) for Windows 11 x64. Compare the SHA-256 hash with the one on the release page. The installer has no Authenticode signature.

1. Run `Dualink-Setup.exe` to install for your account. For a portable copy, extract the entire ZIP and open `bin/Dualink.exe`.
2. On first launch, choose **Language**. Setup opens in English. Choose **System** if you want Dualink to follow Windows.
3. Choose when to start and update Dualink, whether to create a desktop shortcut and whether to keep sharing in the system tray when you close the window. You can change these choices in Settings.

Both packages use the same per-user settings. Before uninstalling, select **Home → Manage → Remove device** for each console you want to unpair. The uninstaller leaves settings, recordings and personal files in place.

Dualink requires the Microsoft Visual C++ x64 runtime. Check the publisher before running any redistributable in `bin`. Setup adds no service, driver or firewall rule.

## 日本語

[ダウンロードページ](https://dualink.riyo.me/ja/download/)でWindows 11 x64版を入手し、配布ページのSHA-256と照合してください。インストーラーにはAuthenticode署名がありません。

1. `Dualink-Setup.exe` を実行します。ポータブル版はZIPをすべて展開し、`bin/Dualink.exe` を開きます。
2. 初回設定の **Language** で「日本語」を選びます。Windowsの表示言語に合わせるには **System** を選びます。
3. 自動起動、自動更新、デスクトップアイコン、閉じたときにトレイで共有を続けるかを選びます。あとから「設定」で変更できます。

両方のパッケージが同じユーザー設定を使います。ペアリングを解除するには、アンインストール前に「ホーム」→「管理」→「登録を解除」を選んでください。設定、録画、個人ファイルはアンインストール後も残ります。

Microsoft Visual C++ x64 ランタイムが必要です。`bin` にある再頒布パッケージを使う場合は発行元を確認してください。

[更新方法](updates.md) · [macOS and Linux builds](../README.md#build)

To build the Windows installer, stage the portable package and run `./scripts/installer.ps1` with Inno Setup 6.5 or later. Supply `-Compiler` if ISCC.exe is outside the user installation directory and PATH.
