# Dualink

[English](README.md) · [公式サイト](https://dualinkhq.github.io/Website/) · [ビルド結果](https://github.com/DualinkHQ/Dualink/actions) · [配布](https://github.com/DualinkHQ/Dualink/releases)

同じ LAN の PC と 3DS をつなぐ無料の独立した homebrew プロジェクトです。任天堂との提携はありません。初回版は未署名の実験版です。New / Old とも実機検証は未実施です。[検証表](docs/verification.md)も確認してください。

「ゲームビューア」→「3D 本体」で6機種の[本体ビュー](docs/console.md)を使えます。内外の色、開き角度、背景透過の「本体のみ」表示を選べます。PC用の割り当ては「コントローラー」のボタンを直接クリックして編集します。開閉状態を送るには PC 版と 3DS 版を同時に更新してください。

## 使い始める

1. [Windows セットアップ](docs/install.md)を使うか、x64 版の ZIP 全体を展開し、`bin/Dualink.exe` を起動します。ビューアのデモは本体なしで試せます。
2. PC を操作するには、既存の homebrew 環境で `sdmc:/3ds/Dualink/Dualink.3dsx` を起動します。CIA は対応環境向けの別形式です。使用前にタイトル ID の衝突を確認してください。
3. PC の「接続」で LAN と「端末をペアリング」を選びます。本体から PC を選ぶか IPv4 を手入力し、3 分以内に表示された 32 桁のキーを入力して PC で許可します。登録は 1 台までです。SD の設定ファイルは公開しないでください。
4. 「PC リモート」で映像ソースを確認し、映像、操作、音声を個別に許可します。全停止は Ctrl+Shift+F12 です。共有フォルダには専用の空フォルダを選びます。共有先変更で切断します。
5. 実機ゲームを映す場合は本体の Dualink を終了し、既存の NTR-HR 環境とゲームを起動します。PC に本体 IP と機種を入力し、ゲームビューアを開きます。入力には別途 Luma の InputRedirection が必要です。これらの通信には認証・暗号化がないため、信頼できる閉じた LAN で使ってください。ポートを外部に開放しないでください。

New 系は MVD 試行と JPEG、Old 系は JPEG を使用します。ゲーム配信は機種、タイトル、外部環境に依存します。DS / DSiWare / GBA 互換モードは対象外です。Windows 11 x64 では通常権限で利用します。追加ドライバーの自動導入はありません。macOS 13 以降では画面収録とアクセシビリティの許可が必要です。Linux は X11 と PulseAudio を使用し、Wayland の画面取得はポータル依存で XTest 入力は無効です。

## 開発

Windows の Visual Studio C++、Windows SDK、PowerShell 7、CMake 3.28 以降、Python 3.10 以降、Ninja を用意します。Qt は 6.8.3 MSVC 2022 x64 版を使います。ルートで順番に実行します。

```powershell
./scripts/setup.ps1
./scripts/build.ps1
./scripts/check.ps1
./scripts/dev.ps1
./scripts/package.ps1
```

セットアップは Inno Setup 6.3 以降で `./scripts/installer.ps1` を実行します。3DS は [専用の devkitARM 環境](docs/3ds.ja.md) で `./apps/3ds/build.ps1` を実行します。ほかの OS の依存は [CI 定義](.github/workflows/desktop.yml) を参照してください。[ゲームビューア](docs/viewer.ja.md)、[通信仕様](docs/wire.md)と[ライセンス](licenses)を同梱します。独自部分は MIT です。
