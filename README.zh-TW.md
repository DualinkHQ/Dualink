# Dualink

[English](README.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [简体中文](README.zh-CN.md) · **繁體中文** · [Français](README.fr.md)

[官方網站](https://dualink.riyo.me/zh-tw/) · [建置結果](https://github.com/DualinkHQ/Dualink/actions) · [下載](https://github.com/DualinkHQ/Dualink/releases)

Dualink 是一款**免費且開放原始碼**的應用程式。您可以在 PC 上觀看 3DS 的上下螢幕，也可以將 3DS 當作無線觸控板或控制器。請將兩台裝置連上同一個可信的區域網路。本專案獨立於任天堂。

請到[下載頁面](https://dualink.riyo.me/zh-tw/download/)取得 Windows x64 安裝程式及 3DS 版。從 HOME 選單啟動請選 CIA，使用 Homebrew Launcher 請選 3DSX。Windows 初次設定時會顯示英文，在 **Language** 選擇 **繁體中文** 即可切換。

[驗證記錄](docs/verification.md) · [通訊協定](docs/wire.md)

## 開始使用

1. 將兩台裝置連到同一個可信的區域網路，啟動 [Windows 版 Dualink](docs/install.md)與 [3DS 版 Dualink](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md)。
2. 在 3DS 上選擇**投放到電腦**，從 HOME 選單啟動遊戲，再於 PC 上開啟3DS 畫面鏡像。已配對主機的 IP 位址會自動填入，也可以手動輸入 IP 位址，無需 PIN。投放畫面需要 Luma3DS v13 或更新版本及 3GX 載入器。如要用 PC 操作遊戲，請在 3DS 的 Rosalina 選單啟用 InputRedirection，然後在檢視器中按 F8。
3. **用 3DS 操作 PC**。在兩台裝置上選擇**控制電腦**。首次連線時，在 3DS 輸入 PC 顯示的四位數 PIN，再回到 PC 核准連線。核准後會自動分享所選螢幕。PC 操作與音訊可分別允許。按 Ctrl+Shift+F12 可停止所有工作階段。
4. NTR 與 Luma 的通訊未經加密。請在可信的區域網路使用，避免將連接埠暴露到網際網路。

## 3DS 畫面鏡像與 PC 遠端控制

在3DS 畫面鏡像的 [3D 主機檢視](docs/console.md)中，可以選擇六種機型之一，並調整外殼、內側顏色與上蓋角度。按 Esc 或 F11 離開全螢幕。僅顯示主機的視窗可以用滑鼠右鍵拖曳，用滾輪調整大小。

連線前可選擇要分享的螢幕。3DS 上可設定完整顯示、填滿螢幕、縮放、跟隨指標或手動移動畫面。在 PC 端允許切換螢幕後，就能用 3DS 切換正在分享的整個螢幕。分享視窗或指定範圍時無法使用此切換功能。

預設啟用低延遲模式。PC 會自動調整壓縮，以最高 60 fps 為目標。分享時可查看傳送與解碼幀率。畫格往返時間包含編碼、傳輸、解碼及回覆時間，螢幕更新時間另計。若要手動設定畫質和幀率上限，可關閉低延遲模式。

可在控制器頁面點選 3D 主機上的按鍵來對應 PC 按鍵。快速操作面板有兩頁。檔案頁面可選擇 PC 共用資料夾，使用拖放或傳輸按鈕傳送檔案。共用範圍限於資料夾下一層的項目。配對資訊、IP 位址、機身配色與共用資料夾會依裝置儲存。

## 安裝、更新與語言

Windows 初始設定可選擇語言、自動更新、登入時啟動、桌面捷徑，以及關閉時縮到系統匣。縮到系統匣後，進行中的工作階段會繼續運作。自動更新會在背景下載，並在結束應用程式時套用。更新資訊清單具有 Dualink 專案簽章。Windows 安裝程式未使用 Authenticode 簽章。

在 3DS 主畫面選擇**檢查更新**後，可安裝通過驗證的 CIA 或取代正在使用的 3DSX。檢查更新所用的時間可與連線的 PC 同步，也可以手動校準。請參閱[更新與復原說明](docs/updates.md)。

在 PC 的設定頁面及 3DS 主畫面或設定頁面，都可選擇 English、日本語、한국어、简体中文或繁體中文。各裝置會分別儲存所選語言。PC 主畫面支援方向鍵與 Enter，也可在設定中關閉背景移動與轉場動畫。另請參閱 [CJK 字型授權](licenses/Noto.txt)和[字型更新說明](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md#display-language)。

## 相容性

| 平台 | 支援情況與條件 |
| --- | --- |
| New 3DS 系列及 New 2DS XL | JPEG、實驗性的 MVD H.264 解碼，以及主機支援的額外操控 |
| 初代 3DS 系列及 2DS | JPEG 與控制器模式。串流取決於執行環境及遊戲。 |
| Windows 11 x64 | MSVC、Qt Quick、WASAPI 回送。SendInput 用於未提升權限的程式。 |
| macOS 13 或更新版本 | 需要螢幕錄製與輔助使用權限。建置未簽章。 |
| Linux | X11/XTest 輸入、PulseAudio 監聽來源，可選 uinput。Wayland 擷取依賴入口網站，XTest 輸入停用。 |

應用程式不會安裝驅動程式。Windows 的虛擬控制器可選用已安裝的 ViGEm。3DS 畫面鏡像的支援範圍不包括 DS、DSiWare 與 GBA 相容模式。

## 建置

Windows x64 需要 PowerShell 7、Visual Studio Desktop C++、Windows SDK、Python 3.10 或更新版本、CMake 3.28 或更新版本、Ninja 及 Qt 6.8.3 MSVC 2022 x64。請在儲存庫根目錄執行下列指令。

```powershell
./scripts/setup.ps1
./scripts/build.ps1
./scripts/check.ps1
./scripts/dev.ps1
./scripts/package.ps1
```

其他 PC 系統請將 `CMAKE_PREFIX_PATH` 指向 Qt，再依序執行 `cmake --preset desktop`、`cmake --build --preset desktop`、`ctest --preset desktop`、`cmake --install out/pc`。Linux 需要 X11、Xtst 與 PulseAudio 開發套件，詳細依賴請見 [CI 設定](https://github.com/DualinkHQ/Dualink/blob/main/.github/workflows/desktop.yml)。3DS 版需在[獨立的 devkitARM 環境](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md)中建置。Windows 可用 `./apps/3ds/build.ps1` 透過 WSL 建置。

[3DS 畫面鏡像](docs/viewer.md) · [3DS 驗證](docs/3ds-verification.md) · [第三方授權](licenses)

PC 應用程式及共用通訊程式碼採用 [MIT](LICENSE)，3DS 應用程式採用 [GPL-2.0-only](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/LICENSING.md)。
