# Dualink

[English](README.md) · [公式サイト](https://dualinkhq.github.io/Website/) · [ビルド結果](https://github.com/DualinkHQ/Dualink/actions) · [配布](https://github.com/DualinkHQ/Dualink/releases)

同じ LAN の PC と 3DS をつなぐ無料の独立した homebrew プロジェクトです。任天堂との提携はありません。初回版は未署名の実験版です。New 3DS LLで3.6 HRを起動した利用者から、ゲーム配信で60 fpsの表示と音声再生の報告があります。新版のNTR-HR読み込みは実機未確認です。[検証表](docs/verification.md)も確認してください。

「ゲームビューア」→「3D 本体」で6機種の[本体ビュー](docs/console.md)を使えます。内外の色、開き角度、背景透過の「本体のみ」表示を選べます。PC用の割り当ては「コントローラー」のボタンを直接クリックして編集します。開閉状態を送るには PC 版と 3DS 版を同時に更新してください。

「コントローラー」は左の本体図から右の割り当てを編集できます。「操作パネル」は 2 ページ分のボタンをまとめて編集し、実行は本体から行います。「ファイル」では PC と SD の一覧間でドラッグするか、選択して送受信します。共有先の変更で再接続は不要です。共有する対象はフォルダ直下のファイルだけです。

「PC リモート」では「低遅延モード」が初期設定でオンです。最大60 fpsを目標に、PCが圧縮率と細部の情報量を調整します。映像の共有中に送信と3DSの復号のfpsを比較できます。「映像の往復」は圧縮開始から3DSの復号確認が戻るまでの時間で、液晶表示までの時間は含みません。手動で画質や上限を決める場合は低遅延モードをオフにします。実際の速度は画面の取得速度、無線環境、本体の処理能力に依存します。

[Directテスト版](docs/3ds.ja.md#directテスト版) は、起動済みの配信に使う本体IPを表示します。ビューアはPC側で開きます。「HOMEに戻る」はPCに再接続せずに3DSアプリを終了します。本体を再起動したあとにNTR-HRを起動する機能はありません。

## 本体を追加する

ホームの「デバイスを追加」で名前を付け、4桁の PIN でペアリングするか、ゲーム用に IP だけ登録します。「使う本体」で選択し、「管理」で名前変更や登録解除ができます。選択した 1 台だけが再接続できます。接続中の切り替えでは確認後に共有と操作を停止します。外装・内装の色や共有フォルダは本体別です。

## 使い始める

1. PC 版を起動し、本体の HOME メニューから Dualink を開きます。初回の導入は [3DS 版の説明](docs/3ds.ja.md)と[Windows 版の説明](docs/install.md)を確認してください。
2. **ゲームを映す** — 本体の「ゲームを映す」を押すと、Dualink が同梱の NTR-HR 3.6 HR を読み込んで HOME に戻ります（Luma3DS v13 以降の 3GX ローダーが必要）。HOME でゲームを起動します。NTR-HR がすでに動作中なら読み込み直しません。PC のホームで「ゲームを映す」を選びます。登録済みの本体 IP を自動入力します。変更はホーム、ビューア、ビューア設定で行えます。PIN は不要です。実機を PC から操作するには Luma InputRedirection を有効にします。
3. **PC を操作する** — 両端で「PC を操作する」を選び、初回は PC に表示される 4 桁の PIN を 3DS に入力して PC で許可します。画面共有・入力・音声はそれぞれオンにできます。Ctrl+Shift+F12 で全停止します。
4. 全画面ではマウスを動かして「元に戻す」をクリックするか Esc / F11 を押します。「本体のみ」の移動は右ドラッグ、窓ごとの拡大縮小はホイールです。
5. NTR / Luma の通信は暗号化されません。信頼できる LAN で使い、ポートを外部に開放しないでください。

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

セットアップは Inno Setup 6.3 以降で `./scripts/installer.ps1` を実行します。3DS は [専用の devkitARM 環境](docs/3ds.ja.md) で `./apps/3ds/build.ps1` を実行します。ほかの OS の依存は [CI 定義](.github/workflows/desktop.yml) を参照してください。[ゲームビューア](docs/viewer.ja.md)、[通信仕様](docs/wire.md)と[ライセンス](licenses)を同梱します。PC版と共通通信コードは[MIT](LICENSE)、3DS版は[GPLv2のみ](apps/3ds/LICENSING.md)です。
