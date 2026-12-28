# Install / インストール

Windows 11 x64 packages are unsigned. Use either the per-user setup or the complete portable ZIP. Compare the SHA-256 of the downloaded file with the release. The installer writes to the current user's Programs directory by default. It does not register a service, change the firewall or install a driver. A recent Microsoft Visual C++ x64 runtime is required. The Microsoft redistributable provided by the Qt deployment tool is in bin if needed. Verify its publisher before installing it.

Portable mode keeps the same per-user settings as setup. Select Home → Manage → Remove device before uninstalling to revoke pairing. The uninstaller retains settings, recordings and personal files. On Linux install the exact Qt runtime documented in the README, including Multimedia and Quick Controls, plus X11/XTest and PulseAudio. The macOS archive is for Apple Silicon and has no Developer ID signature or notarization. Verify the source or build locally.

Windows 11 x64 では、ユーザー単位のセットアップまたはポータブル ZIP を選べます。配布物は未署名です。ダウンロード後にリリースの SHA-256 と照合してください。ZIP はすべて展開して bin/Dualink.exe を起動します。Microsoft Visual C++ x64 ランタイムが必要です。必要に応じて同梱された Microsoft 再頒布パッケージの発行元を確認して導入してください。

セットアップはサービス、ドライバー、ファイアウォール規則を追加しません。登録端末を解除するにはアンインストールの前に「ホーム」→「管理」→「登録を解除」を選んでください。設定、録画、利用者のファイルは自動削除されません。Linux は開発手順記載の Qt ランタイム、X11、XTest、PulseAudio が必要です。macOS は Apple Silicon 向けで Developer ID 署名・公証はありません。

See [updates and Windows setup](updates.md) for automatic updates, tray behavior and distribution signing.

To build setup after the portable layout is staged, run `./scripts/installer.ps1` with Inno Setup 6.5+ installed. Supply `-Compiler` if ISCC.exe is outside the user installation directory and PATH.
