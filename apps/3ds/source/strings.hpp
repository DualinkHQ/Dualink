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
constexpr Words viewFromPC{"Use this IP in the PC game viewer.","PCのゲームビューアに下のIPを入力します。"};
constexpr Words selfAddress{"This system's IP","本体のIPアドレス"};
constexpr Words checkWifi{"Check Wi-Fi","Wi-Fiを確認してください"};
constexpr Words returnHelp{"Return to HOME, then start your game.","HOMEに戻ってゲームを起動します。"};
constexpr Words endControl{"Returning ends PC control.","HOMEに戻るとPC操作を終了します。"};
constexpr Words localExit{"No PC connection needed to exit.","PC未接続でもHOMEに戻れます。"};
constexpr Words guideBack{"Back to Dualink","Dualinkに戻る"};
constexpr Words homeMenu{"Return to HOME","HOMEに戻る"};
#else
constexpr Words playPC{"Play on PC","ゲームを映す"};
constexpr Words gameSubtitle{"Loads NTR-HR, then exits to HOME.","NTR-HRを読み込み、HOMEに戻ります。"};
constexpr Words gameTitle{"Load NTR-HR 3.6 HR","NTR-HR 3.6 HRを読み込む"};
constexpr Words reboot{"Restart console","本体を再起動"};
constexpr Words gameState[] = {
    {"",""},
    {"Preparing NTR-HR","NTR-HRを準備中"},
    {"Starting NTR-HR","NTR-HRを起動中"},
    {"NTR-HR is ready","NTR-HRを読み込みました"},
    {"Could not write NTR-HR","NTR-HRを書き出せません"},
    {"Could not start NTR-HR","NTR-HRを起動できません"},
    {"Restart is required","再起動が必要です"}
};
constexpr Words gameHelp[] = {
    {"",""},
    {"Writing the bundled 3.6 HR files to the SD card.","同梱の3.6 HRをSDカードに書き出しています。"},
    {"Keep the system open and the SD card inserted.","本体を閉じたりSDを抜いたりしないでください。"},
    {"Returning to HOME. Start your game from there.","HOMEに戻ります。そこからゲームを起動してください。"},
    {"Check free space and the SD card, then retry.","SDカードの空き容量と状態を確認して再試行します。"},
    {"Luma3DS v13+ with the 3GX loader and a supported firmware are required.","Luma3DS v13以降の3GXローダーと対応ファームウェアが必要です。"},
    {"Restart, then try again.","再起動してからもう一度お試しください。"}
};
constexpr Words gameFooter{"A connected PC is notified when NTR-HR starts.","接続中のPCには起動時にビューア切替を通知します。"};
constexpr Words cardSubtitle{"Bundled payload · regular mode","同梱ペイロード / 通常モード"};
constexpr Words cardRequirement{"Requires Luma3DS v13+ (3GX loader).","Luma3DS v13以降（3GXローダー）が必要です。"};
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
