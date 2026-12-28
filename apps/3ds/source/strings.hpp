// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <string>

namespace pad {
// UTF-8, rendered with the console system font.
struct Words {
    const char *en;
    const char *ja;
    const char *operator()(bool japanese) const { return japanese ? ja : en; }
};
namespace word {
constexpr Words controlPC{"Control PC","PCを操作する"};
constexpr Words pcSubtitle{"Touchpad, panel and files","タッチパッド・パネル・ファイル"};
constexpr Words ways{"Choose a mode","使い方を選択"};
constexpr Words onPc{"Use this system to control your computer.","この本体からPCをリモート操作します。"};
constexpr Words back{"Back","戻る"};
#ifdef DUALINK_DIRECT
constexpr Words playPC{"Game viewer","ゲームビューア"};
constexpr Words existingStream{"View an active stream","起動済みの配信を表示"};
constexpr Words alreadyStreaming{"NTR-HR must already be running.","NTR-HRが起動している場合に使えます。"};
constexpr Words viewFromPC{"Enter this IP in the PC viewer.","PCのゲームビューアに下のIPを入力します。"};
constexpr Words selfAddress{"This system's IP","本体のIPアドレス"};
constexpr Words checkWifi{"Check Wi-Fi","Wi-Fiを確認してください"};
constexpr Words notifyPC{"Open viewer on PC","PCでビューアを開く"};
constexpr Words notifyHelp{"The paired PC must be listening.","登録したPCを接続待ちにしてから通知できます。"};
constexpr Words returnHelp{"Return to HOME and start the game.","HOMEに戻ってゲームを起動してください。"};
constexpr Words homeMenu{"Return to HOME","HOMEに戻る"};
#else
constexpr Words playPC{"Play on PC","ゲームを映す"};
constexpr Words playSubtitle{"Stream both screens","上下画面をPCへ配信"};
constexpr Words playHR{"Set 3.6 HR as default","3.6 HR を既定にして起動"};
constexpr Words playHRButton{"Play on PC · 3.6 HR","ゲームを映す · 3.6 HR"};
constexpr Words hrWait{"Leave the buttons untouched for 3 seconds.","ボタンを押さずに約3秒待ちます。"};
constexpr Words hrOpen{"Open Selector","Selectorを開く"};
constexpr Words hrSetup{"Finish setup first if prompted.","初回は案内に従って設定します。"};
constexpr Words hrPick{"Choose 3.6 HR on the version screen.","版の選択画面で「3.6 HR」を選びます。"};
constexpr Words onConsole{"View a game running on this system.","この本体で遊ぶゲームをPCに映します。"};
constexpr Words install{"Install & open","導入して開く"};
constexpr Words gameState[] = {
    {"",""},
    {"Checking streaming setup","配信の準備を確認中"},
    {"Set up game streaming?","ゲーム配信を設定しますか？"},
    {"Installing on SD","SDカードに導入中"},
    {"Opening BootNTR Selector","BootNTR Selectorを開きます"},
    {"Set up game streaming","ゲーム配信の準備"},
    {"The file does not match","ファイルが一致しません"},
    {"Installation unavailable","本体の権限を確認してください"},
    {"This title ID is in use","同じタイトルIDが使われています"},
    {"SD card space is low","SDカードの空き容量が不足しています"},
    {"Could not finish setup","導入を完了できませんでした"},
    {"Open from the HOME Menu","HOMEメニューから開いてください"},
    {"Choose 3.6 HR in Selector","Selectorで「3.6 HR」を選択"}
};
constexpr Words gameHelp[] = {
    {"",""},
    {"Matching the official release with SHA-256.","配布元のSHA-256と照合しています。"},
    {"Adds BootNTR Selector to your HOME Menu.","HOMEにBootNTR Selectorを追加します。"},
    {"Keep the system open and the SD card inserted.","本体を閉じたりSDを抜いたりしないでください。"},
    {"Start the game after the selector is ready.","準備が完了したらゲームを起動します。"},
    {"Put the official regular CIA in the folder below.","下の場所に配布元の通常版CIAを置きます。"},
    {"Use the exact regular release, not Mode3.","Mode3以外の指定された通常版が必要です。"},
    {"Use an existing setup that supports AM and APT.","AM・APTを利用できる環境が必要です。"},
    {"No replacement. Check the existing or pending title.","上書きしません。既存・導入途中の項目を確認します。"},
    {"Free some space, then try again.","空き容量を増やしてから再試行します。"},
    {"Check the SD card and your existing setup.","SDカードと本体の環境を確認します。"},
    {"This loader cannot switch apps directly.","この環境ではアプリを直接切り替えられません。"},
    {"No compatible saved preference was available.","自動選択用の設定を確認できませんでした。"}
};
constexpr Words gameSend{"Dualink will notify the connected PC and exit.","接続中のPCに通知してDualinkを終了します。"};
constexpr Words gameManual{"Open the viewer manually on the PC.","PC側でビューアを手動で開いてください。"};
constexpr Words verified{"SHA-256 verified","SHA-256 一致"};
constexpr Words bundledSource{"Included in this copy of Dualink","このDualinkに同梱済み"};
constexpr Words selectorRole{"Starts NTR-HR to send game video.","ゲーム映像を送るNTR-HRを起動します。"};
constexpr Words once{"One-time setup","初回のみインストール"};
constexpr Words gameSource{"Official file on your SD card","配布元のファイルを置く場所"};
constexpr Words manualSelector{"If installed, open BootNTR Selector manually.","導入済みなら手動でBootNTR Selectorを開きます。"};
constexpr Words regular{"Regular edition","通常版"};
#endif
constexpr Words state[] = {
    {"Choose your PC","接続先を選択"},
    {"Connecting…","接続中…"},
    {"Checking PIN…","認証中…"},
    {"Approve on your PC","PCで接続を許可してください"},
    {"Connected","接続中"},
    {"Cannot reach the PC","PCに接続できません"},
    {"Check or renew your PIN","PINを確認・再発行してください"},
    {"PC timed out","タイムアウトしました"},
    {"Connection closed","接続が終了しました"},
    {"Incompatible data","データの形式が違います"},
    {"Link overloaded","通信が混雑しています"}
};
constexpr Words files[] = {
    {"Tap a file to select","ファイルを選択"},
    {"Waiting…","待機中…"},
    {"Transferring","転送中"},
    {"Saved on SD","SDに保存しました"},
    {"Saved on PC","PCに保存しました"},
    {"Cancelled or refused","中止・許可されていません"},
    {"File rejected","ファイルを拒否しました"},
    {"Check free space","空き容量を確認してください"},
    {"Name already exists","同名のファイルがあります"},
    {"Digest mismatch","検証に失敗しました"},
    {"Cannot read SD","SDを読めません"},
    {"Transfer failed","転送に失敗しました"}
};
constexpr Words tabs[] = {{"Pad","パッド"},{"Panel","パネル"},{"Files","ファイル"},{"Settings","設定"}};
constexpr Words unavailable{"Wi-Fi services unavailable","通信サービスを利用できません"};
constexpr Words listen{"Start listening in Dualink on your PC.","PCのDualinkで待ち受けを開始します。"};
constexpr Words verify{"Use a trusted LAN. Check the PC address.","信頼できるLANでPCのIPを確認します。"};
constexpr Words discover{"Find PCs on LAN","LAN内を検索"};
constexpr Words discoveryOn{"Searching…","検索中…"};
constexpr Words retryPC{"Retry","再試行"};
constexpr Words choose{"Pair","ペア設定"};
constexpr Words enterIP{"Enter IP","IP入力"};
constexpr Words enterKey{"Enter the 4-digit PIN shown on the PC","PCに表示された4桁のPINを入力"};
constexpr Words privateIP{"Enter a private IPv4 address","LAN内のIPv4アドレスを入力"};
constexpr Words wrongKey{"Enter exactly 4 digits","0～9の数字を4桁入力"};
constexpr Words waitKey{"Request a fresh PIN on the PC.","PCでPINを発行します。"};
constexpr Words notSaved{"Cannot save settings on the SD card","SDに設定を保存できません"};
constexpr Words reconnect{"Reconnect","再接続"};
constexpr Words retry{"Retry","再試行"};
constexpr Words forget{"Forget PC","登録解除"};
constexpr Words confirmForget{"Forget this PC?","登録解除しますか？"};
constexpr Words unpaired{"Revoke access on the PC too.","PC側でも許可を取り消してください。"};
constexpr Words cancel{"Cancel","中止"};
constexpr Words saved{"Saved PC","登録済みPC"};
constexpr Words waiting{"No video yet. Check sharing on your PC.","映像待ち。PC側の共有を確認してください。"};
constexpr Words control{"Controller & panel","コントローラーとパネル"};
constexpr Words remote{"PC remote","PCリモート"};
constexpr Words release{"START + SELECT   Disconnect","START + SELECT   切断"};
constexpr Words exit{"START   Exit","START   終了"};
constexpr Words disconnected{"Disconnected. Reconnect when ready.","切断しました。再接続できます。"};
constexpr Words tap{"Tap to click","タップでクリック"};
constexpr Words move{"Slide to move","なぞって移動"};
constexpr Words wheel{"Scroll","スクロール"};
constexpr Words drag{"Drag","ドラッグ"};
constexpr Words releaseDrag{"Drop","ドロップ"};
constexpr Words left{"Left","左"};
constexpr Words right{"Right","右"};
constexpr Words type{"Type","文字入力"};
constexpr Words write{"Send text to the PC","PCへ文字を送る"};
constexpr Words gyro{"Hold R for gyro","R長押しでジャイロ"};
constexpr Words noGyro{"Gyro unavailable","ジャイロ利用不可"};
constexpr Words gyroOff{"Gyro off","ジャイロ停止"};
constexpr Words profile{"Profile","プロファイル"};
constexpr Words audioOn{"Sound on","音声オン"};
constexpr Words mute{"Muted","消音"};
constexpr Words noSound{"DSP unavailable","音声利用不可"};
constexpr Words disconnect{"Disconnect","切断する"};
constexpr Words download{"Save to SD","SDへ保存"};
constexpr Words upload{"Send to PC","PCへ送る"};
constexpr Words update{"Refresh","更新"};
constexpr Words off{"Off","オフ"};
constexpr Words empty{"No files to show","表示できるファイルなし"};
constexpr Words disable{"Stop input","入力を停止"};
constexpr Words enable{"Resume input","入力を再開"};
constexpr Words stopped{"Input paused","入力停止中"};
constexpr Words languages{"日本語","English"};
constexpr Words newKey{"Pair again","再ペア設定"};
constexpr Words controls{"A  Confirm    B  Back","A  決定    B  戻る"};
constexpr Words filesHere{"SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/"};
constexpr Words onlyCode{"Connect only to a PC you trust.","ご自身のPCにのみ接続します。"};
constexpr Words busy{"Finish the transfer first","転送終了をお待ちください"};
constexpr Words noData{"Waiting for PC status","PCの情報を待機中"};
constexpr Words recenter{"Hold still as you press R to center.","Rを押す瞬間の姿勢を基準にします。"};
}
}
