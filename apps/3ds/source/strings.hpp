// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <string>

namespace pad {
// The language order is also used in the reserved byte of DL1 settings.
enum class Language : unsigned char { English, Japanese, Korean, Simplified, Traditional, Count };
constexpr const char *languageNames[] = {"English","日本語","한국어","简体中文","繁體中文"};
constexpr int languageCount = static_cast<int>(Language::Count);
static_assert(sizeof languageNames / sizeof *languageNames == languageCount);

constexpr Language storedLanguage(unsigned flags, unsigned selection) {
    if (selection >= 2 && selection < languageCount) return static_cast<Language>(selection);
    return flags & 1 ? Language::Japanese : Language::English;
}

struct Words {
    const char *en, *ja, *ko, *zh, *tw;
    constexpr const char *operator()(Language language) const {
        switch (language) {
        case Language::Japanese: return ja;
        case Language::Korean: return ko;
        case Language::Simplified: return zh;
        case Language::Traditional: return tw;
        default: return en;
        }
    }
};
namespace word {
constexpr Words controlPC{"Control PC","PCを操作する","PC 조작","控制电脑","控制電腦"};
constexpr Words pcSubtitle{"Touchpad, panel and files","タッチパッド・パネル・ファイル","터치패드 · 패널 · 파일","触控板、面板和文件","觸控板、面板與檔案"};
constexpr Words ways{"Choose a mode","使い方を選択","모드 선택","选择模式","選擇模式"};
constexpr Words onPc{"Use this system to control your computer.","この本体からPCをリモート操作します。","이 기기로 PC를 원격 조작합니다.","使用本机远程控制电脑。","使用本機遠端控制電腦。"};
constexpr Words back{"Back","戻る","뒤로","返回","返回"};
constexpr Words playPC{"Play on PC","ゲームを映す","PC로 게임 보기","投屏到电脑","投放到電腦"};
constexpr Words gameSubtitle{"Loads NTR-HR, then exits to HOME.","NTR-HRを読み込み、HOMEに戻ります。","NTR-HR 실행 후 HOME 복귀","加载 NTR-HR 并返回 HOME","載入 NTR-HR 並返回 HOME"};
constexpr Words gameTitle{"Load NTR-HR 3.6 HR","NTR-HR 3.6 HRを読み込む","NTR-HR 3.6 HR 불러오기","加载 NTR-HR 3.6 HR","載入 NTR-HR 3.6 HR"};
constexpr Words reboot{"Restart console","本体を再起動","본체 다시 시작","重启主机","重新啟動主機"};
constexpr Words gameState[] = {
    {"","","","",""},
    {"Preparing NTR-HR","NTR-HRを準備中","NTR-HR 준비 중","正在准备 NTR-HR","正在準備 NTR-HR"},
    {"Starting NTR-HR","NTR-HRを起動中","NTR-HR 실행 중","正在启动 NTR-HR","正在啟動 NTR-HR"},
    {"NTR-HR is ready","NTR-HRを読み込みました","NTR-HR 준비 완료","NTR-HR 已就绪","NTR-HR 已就緒"},
    {"Could not write NTR-HR","NTR-HRを書き出せません","NTR-HR 쓰기 실패","无法写入 NTR-HR","無法寫入 NTR-HR"},
    {"Could not start NTR-HR","NTR-HRを起動できません","NTR-HR 실행 실패","无法启动 NTR-HR","無法啟動 NTR-HR"},
    {"Restart is required","再起動が必要です","다시 시작해야 합니다","需要重启","需要重新啟動"}
};
constexpr Words gameHelp[] = {
    {"","","","",""},
    {"Writing the bundled 3.6 HR files to the SD card.","同梱の3.6 HRをSDカードに書き出しています。","SD 카드에 내장 3.6 HR 파일을 쓰는 중입니다.","正在将内置的 3.6 HR 写入 SD 卡。","正在將內建的 3.6 HR 寫入 SD 卡。"},
    {"Keep the system open and the SD card inserted.","本体を閉じたりSDを抜いたりしないでください。","본체를 닫거나 SD 카드를 빼지 마세요.","请勿合上主机或取出 SD 卡。","請勿闔上主機或取出 SD 卡。"},
    {"Returning to HOME. Start your game from there.","HOMEに戻ります。そこからゲームを起動してください。","HOME으로 돌아갑니다. 게임을 시작하세요.","正在返回 HOME。请从那里启动游戏。","正在返回 HOME。請從那裡啟動遊戲。"},
    {"Check free space and the SD card, then retry.","SDカードの空き容量と状態を確認して再試行します。","SD 카드와 여유 공간을 확인하고 다시 시도하세요.","请检查 SD 卡及剩余空间后重试。","請檢查 SD 卡與剩餘空間後再試。"},
    {"Luma3DS v13+ with the 3GX loader and a supported firmware are required.","Luma3DS v13以降の3GXローダーと対応ファームウェアが必要です。","Luma3DS v13 이상, 3GX 로더와 호환 펌웨어가 필요합니다.","需要 Luma3DS v13 以上、3GX 加载器和兼容固件。","需要 Luma3DS v13 以上、3GX 載入器與相容韌體。"},
    {"Restart, then try again.","再起動してからもう一度お試しください。","다시 시작한 후 재시도하세요.","请重启后再试。","請重新啟動後再試。"}
};
constexpr Words gameFooter{"PC remote ends before game streaming starts.","PCリモートを終了してゲーム配信に切り替えます。","PC 조작을 종료하고 게임 전송을 시작합니다.","结束电脑控制后开始游戏串流。","結束電腦控制後開始遊戲串流。"};
constexpr Words cardSubtitle{"Bundled payload · regular mode","同梱ペイロード / 通常モード","내장 파일 · 일반 모드","内置组件 · 普通模式","內建元件 · 一般模式"};
constexpr Words cardRequirement{"Requires Luma3DS v13+ (3GX loader).","Luma3DS v13以降（3GXローダー）が必要です。","Luma3DS v13 이상(3GX 로더) 필요","需要 Luma3DS v13 以上（3GX 加载器）","需要 Luma3DS v13 以上（3GX 載入器）"};
constexpr Words state[] = {
    {"Choose your PC","接続先を選択","PC 선택","选择电脑","選擇電腦"},
    {"Connecting…","接続中…","연결 중…","正在连接…","連線中…"},
    {"Checking PIN…","認証中…","PIN 확인 중…","正在验证 PIN…","正在驗證 PIN…"},
    {"Approve on your PC","PCで接続を許可してください","PC에서 허용하세요","请在电脑上允许连接","請在電腦上允許連線"},
    {"Connected","接続中","연결됨","已连接","已連線"},
    {"Cannot reach the PC","PCに接続できません","PC 연결 실패","无法连接电脑","無法連接電腦"},
    {"Check or renew your PIN","PINを確認・再発行してください","PIN 확인 또는 재발급","请检查或更新 PIN","請檢查或更新 PIN"},
    {"PC timed out","タイムアウトしました","PC 응답 시간 초과","电脑响应超时","電腦回應逾時"},
    {"Connection closed","接続が終了しました","연결 종료","连接已断开","連線已中斷"},
    {"Incompatible data","データの形式が違います","호환되지 않는 데이터","数据格式不兼容","資料格式不相容"},
    {"Link overloaded","通信が混雑しています","통신 혼잡","网络拥堵","網路壅塞"}
};
constexpr Words files[] = {
    {"Tap a file to select","ファイルを選択","파일을 눌러 선택하세요","点击选择文件","點選檔案"},
    {"Waiting…","待機中…","대기 중…","等待中…","等待中…"},
    {"Transferring","転送中","전송 중","正在传输","傳輸中"},
    {"Saved on SD","SDに保存しました","SD에 저장됨","已保存到 SD 卡","已儲存到 SD 卡"},
    {"Saved on PC","PCに保存しました","PC에 저장됨","已保存到电脑","已儲存到電腦"},
    {"Cancelled or refused","中止・許可されていません","취소 또는 거부됨","已取消或拒绝","已取消或拒絕"},
    {"File rejected","ファイルを拒否しました","파일 거부됨","文件被拒绝","檔案被拒絕"},
    {"Check free space","空き容量を確認してください","여유 공간 확인","请检查剩余空间","請檢查剩餘空間"},
    {"Name already exists","同名のファイルがあります","같은 이름이 있습니다","名称已存在","名稱已存在"},
    {"Digest mismatch","検証に失敗しました","파일 검증 실패","文件校验失败","檔案驗證失敗"},
    {"Cannot read SD","SDを読めません","SD 읽기 실패","无法读取 SD 卡","無法讀取 SD 卡"},
    {"Transfer failed","転送に失敗しました","전송 실패","传输失败","傳輸失敗"}
};
constexpr Words tabs[] = {
    {"Pad","パッド","패드","触控板","觸控板"},
    {"Panel","パネル","패널","面板","面板"},
    {"Files","ファイル","파일","文件","檔案"},
    {"Settings","設定","설정","设置","設定"},
    {"View","表示","화면","显示","顯示"}};
constexpr Words fit{"Fit","全体","전체","完整","完整"};
constexpr Words fill{"Fill","拡大表示","채우기","铺满","填滿"};
constexpr Words follow{"Follow","追従","따라가기","跟随","跟隨"};
constexpr Words manual{"Manual","手動","수동","手动","手動"};
constexpr Words window{"Window","ウィンドウ","창","窗口","視窗"};
constexpr Words allowSwitch{"Allow monitor switching on PC","PCでモニター切替を許可","PC에서 모니터 전환 허용","请在电脑上允许切换显示器","請在電腦上允許切換螢幕"};
constexpr Words upgrade{"Update Dualink on the PC","PC版を更新してください","PC 앱을 업데이트하세요","请更新电脑版","請更新電腦版"};
constexpr Words shareVideo{"Enable picture sharing on PC","PC側で「映像を共有」をオンにします","PC에서 화면 공유를 켜세요","请在电脑上启用共享画面","請在電腦上啟用分享畫面"};
constexpr Words moveView{"Move view","表示位置","화면 이동","移动画面","移動畫面"};
constexpr Words unavailable{"Wi-Fi services unavailable","通信サービスを利用できません","Wi-Fi를 사용할 수 없습니다","Wi-Fi 服务不可用","無法使用 Wi-Fi 服務"};
constexpr Words listen{"Start listening in Dualink on your PC.","PCのDualinkで待ち受けを開始します。","PC의 Dualink에서 연결 대기를 시작하세요.","在电脑的 Dualink 中开始监听。","請在電腦的 Dualink 開始監聽。"};
constexpr Words verify{"Use a trusted LAN. Check the PC address.","信頼できるLANでPCのIPを確認します。","신뢰하는 LAN에서 PC의 IP를 확인하세요.","请在可信局域网中检查电脑 IP。","請在可信任的區域網路檢查電腦 IP。"};
constexpr Words discover{"Find PCs on LAN","LAN内を検索","LAN에서 PC 찾기","搜索局域网电脑","搜尋區域網路電腦"};
constexpr Words discoveryOn{"Searching…","検索中…","검색 중…","正在搜索…","搜尋中…"};
constexpr Words retryPC{"Retry","再試行","다시 시도","重试","再試一次"};
constexpr Words choose{"Pair","ペア設定","페어링","配对","配對"};
constexpr Words enterIP{"Enter IP","IP入力","IP 입력","输入 IP","輸入 IP"};
constexpr Words enterKey{"Enter the 4-digit PIN shown on the PC","PCに表示された4桁のPINを入力","PC에 표시된 4자리 PIN 입력","输入电脑显示的 4 位 PIN","輸入電腦顯示的 4 位數 PIN"};
constexpr Words privateIP{"Enter a private IPv4 address","LAN内のIPv4アドレスを入力","로컬 IPv4 주소 입력","输入局域网 IPv4 地址","輸入區域網路 IPv4 位址"};
constexpr Words wrongKey{"Enter exactly 4 digits","0～9の数字を4桁入力","숫자 4자리를 입력하세요","请输入 4 位数字","請輸入 4 位數字"};
constexpr Words waitKey{"Request a fresh PIN on the PC.","PCでPINを発行します。","PC에서 새 PIN을 발급받으세요.","请在电脑上获取新 PIN。","請在電腦上取得新 PIN。"};
constexpr Words notSaved{"Cannot save settings on the SD card","SDに設定を保存できません","SD 카드에 설정을 저장할 수 없습니다","无法将设置保存到 SD 卡","無法將設定儲存到 SD 卡"};
constexpr Words reconnect{"Reconnect","再接続","다시 연결","重新连接","重新連線"};
constexpr Words retry{"Retry","再試行","다시 시도","重试","再試一次"};
constexpr Words forget{"Forget PC","登録解除","등록 해제","移除电脑","移除電腦"};
constexpr Words confirmForget{"Forget this PC?","登録解除しますか？","해제할까요?","移除此电脑？","移除此電腦？"};
constexpr Words unpaired{"Revoke access on the PC too.","PC側でも許可を取り消してください。","PC에서도 접근 권한을 해제하세요.","请同时在电脑上撤销授权。","請同時在電腦上撤銷授權。"};
constexpr Words cancel{"Cancel","中止","취소","取消","取消"};
constexpr Words saved{"Saved PC","登録済みPC","등록된 PC","已配对电脑","已配對電腦"};
constexpr Words waiting{"No video yet. Check sharing on your PC.","映像待ち。PC側の共有を確認してください。","영상 대기 중. PC 공유 설정을 확인하세요.","正在等待画面。请检查电脑共享设置。","正在等待畫面。請檢查電腦分享設定。"};
constexpr Words control{"Controller & panel","コントローラーとパネル","컨트롤러와 패널","控制器和面板","控制器與面板"};
constexpr Words remote{"PC remote","PCリモート","PC 리모컨","远程控制","遠端控制"};
constexpr Words release{"START + SELECT   Disconnect","START + SELECT   切断","START + SELECT   연결 끊기","START + SELECT   断开连接","START + SELECT   中斷連線"};
constexpr Words exit{"START   Exit","START   終了","START   종료","START   退出","START   結束"};
constexpr Words disconnected{"Disconnected. Reconnect when ready.","切断しました。再接続できます。","연결이 끊겼습니다. 다시 연결할 수 있습니다.","已断开，随时可以重新连接。","已中斷，隨時可以重新連線。"};
constexpr Words tap{"Tap to click","タップでクリック","탭하여 클릭","轻触点击","輕觸點選"};
constexpr Words move{"Slide to move","なぞって移動","밀어서 이동","滑动移动","滑動移動"};
constexpr Words wheel{"Scroll","スクロール","스크롤","滚动","捲動"};
constexpr Words drag{"Drag","ドラッグ","드래그","拖动","拖曳"};
constexpr Words releaseDrag{"Drop","ドロップ","놓기","放开","放開"};
constexpr Words left{"Left","左","왼쪽","左键","左鍵"};
constexpr Words right{"Right","右","오른쪽","右键","右鍵"};
constexpr Words type{"Type","文字入力","입력","输入","輸入"};
constexpr Words write{"Send text to the PC","PCへ文字を送る","PC로 텍스트 보내기","向电脑发送文字","傳送文字到電腦"};
constexpr Words gyro{"Hold R for gyro","R長押しでジャイロ","R을 길게 눌러 자이로","按住 R 使用陀螺仪","按住 R 使用陀螺儀"};
constexpr Words noGyro{"Gyro unavailable","ジャイロ利用不可","자이로 사용 불가","陀螺仪不可用","無法使用陀螺儀"};
constexpr Words gyroOff{"Gyro off","ジャイロ停止","자이로 꺼짐","陀螺仪已关闭","陀螺儀已關閉"};
constexpr Words profile{"Profile","プロファイル","프로필","配置","設定檔"};
constexpr Words audioOn{"Sound on","音声オン","소리 켜짐","声音已开启","聲音已開啟"};
constexpr Words mute{"Muted","消音","음소거","静音","靜音"};
constexpr Words noSound{"DSP unavailable","音声利用不可","DSP 사용 불가","DSP 不可用","無法使用 DSP"};
constexpr Words disconnect{"Disconnect","切断する","연결 끊기","断开连接","中斷連線"};
constexpr Words download{"Save to SD","SDへ保存","SD에 저장","保存到 SD 卡","儲存到 SD 卡"};
constexpr Words upload{"Send to PC","PCへ送る","PC로 보내기","发送到电脑","傳送到電腦"};
constexpr Words update{"Refresh","更新","새로 고침","刷新","重新整理"};
constexpr Words off{"Off","オフ","꺼짐","关闭","關閉"};
constexpr Words empty{"No files to show","表示できるファイルなし","표시할 파일 없음","没有可显示的文件","沒有可顯示的檔案"};
constexpr Words disable{"Stop input","入力を停止","입력 중지","停止输入","停止輸入"};
constexpr Words enable{"Resume input","入力を再開","입력 재개","恢复输入","恢復輸入"};
constexpr Words stopped{"Input paused","入力停止中","입력 일시 정지","输入已暂停","輸入已暫停"};
constexpr Words updates{"Updates","本体アプリ更新","업데이트","检查更新","檢查更新"};
constexpr Words autoOn{"Auto update   ON","自動更新　オン","자동 업데이트 켜짐","自动更新　开启","自動更新　開啟"};
constexpr Words autoOff{"Auto update   OFF","自動更新　オフ","자동 업데이트 꺼짐","自动更新　关闭","自動更新　關閉"};
constexpr Words checkUpdate{"Check for updates","更新を確認","업데이트 확인","检查更新","檢查更新"};
constexpr Words install{"Install update","更新を適用","업데이트 설치","安装更新","安裝更新"};
constexpr Words keepOpen{"Keep the system open and powered on.","本体を開いたまま電源を切らずにお待ちください。","본체를 열고 전원을 유지하세요.","请勿合上主机或关闭电源。","請勿闔上主機或關閉電源。"};
constexpr Words later{"Later","あとで","나중에","稍后","稍後"};
constexpr Words closeApp{"Exit Dualink","Dualinkを終了","Dualink 종료","退出 Dualink","結束 Dualink"};
constexpr Words setClock{"Set update clock (UTC)","更新用の日時を合わせる（日本時間）","업데이트 시각 설정 (UTC)","设置更新时间 (UTC)","設定更新時間 (UTC)"};
constexpr Words clockHint{"UTC YYYYMMDDhhmm","日本時間を12桁で入力 例 202612311830","UTC YYYYMMDDhhmm","UTC 年月日时分 12位","UTC 年月日時分 12位"};
constexpr Words invalidTime{"Invalid date or time","日時が正しくありません","잘못된 시각","日期或时间有误","日期或時間錯誤"};
constexpr Words clockHelp{"Connect to the PC to sync time","PCリモート接続でも日時を同期できます","PC 연결 시 시각 동기화","连接电脑可同步时间","連接電腦可同步時間"};
constexpr Words updateStates[]={
    {"Check GitHub Releases","GitHub Releasesで更新を確認","GitHub Releases 확인","检查 GitHub Releases","檢查 GitHub Releases"},
    {"Checking…","更新を確認中…","확인 중…","正在检查…","正在檢查…"},
    {"Up to date","最新版です","최신 버전입니다","已是最新版","已是最新版"},
    {"No published update","公開中の更新はありません","공개된 업데이트 없음","暂无更新","暫無更新"},
    {"Downloading…","ダウンロード中…","다운로드 중…","正在下载…","正在下載…"},
    {"Verified update ready","検証済みの更新があります","검증된 업데이트 준비 완료","更新验证成功","更新驗證成功"},
    {"Installing…","更新を適用中…","설치 중…","正在安装…","正在安裝…"},
    {"Updated. Relaunch Dualink.","更新しました。アプリを開き直してください。","설치 완료. 앱을 다시 여세요.","更新完成。请重新打开应用。","更新完成。請重新開啟應用程式。"},
    {"Download interrupted","ダウンロードが中断されました","다운로드 중단","下载中断","下載中斷"},
    {"Update verification failed","更新データの検証に失敗しました","업데이트 검증 실패","更新验证失败","更新驗證失敗"},
    {"Check SD card and free space","SDカードと空き容量を確認してください","SD 카드와 여유 공간 확인","请检查 SD 卡和剩余空间","請檢查 SD 卡與剩餘空間"},
    {"Installation failed","インストールできませんでした","설치 실패","安装失败","安裝失敗"},
    {"Check the title or launch path","タイトルと起動先を確認してください","타이틀 및 실행 경로 확인","请检查软件和启动路径","請檢查軟體與啟動路徑"},
    {"DNS lookup failed","DNSで接続先を検索できません","DNS 조회 실패","DNS 解析失败","DNS 解析失敗"},
    {"Cannot connect to GitHub","GitHubに接続できません","GitHub 연결 실패","无法连接 GitHub","無法連線到 GitHub"},
    {"Check the update clock","証明書の有効期間外です。日時を確認","업데이트 시각 확인","请检查更新时间","請檢查更新時間"},
    {"Certificate not trusted","サーバー証明書を確認できません","인증서 확인 실패","证书验证失败","憑證驗證失敗"},
    {"TLS connection failed","TLS接続に失敗しました","TLS 연결 실패","TLS 连接失败","TLS 連線失敗"},
    {"Unexpected server response","配布ファイルの応答が不正です","서버 응답 오류","服务器响应异常","伺服器回應異常"}
};
constexpr Words languages{"Language","表示言語","언어","语言","語言"};
constexpr Words newKey{"Pair again","再ペア設定","다시 페어링","重新配对","重新配對"};
constexpr Words controls{"A  Confirm    B  Back","A  決定    B  戻る","A  확인    B  뒤로","A  确认    B  返回","A  確認    B  返回"};
constexpr Words filesHere{"SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/"};
constexpr Words onlyCode{"Connect only to a PC you trust.","ご自身のPCにのみ接続します。","신뢰하는 PC에만 연결하세요.","仅连接可信的电脑。","僅連接可信任的電腦。"};
constexpr Words busy{"Finish the transfer first","転送終了をお待ちください","먼저 전송을 완료하세요","请先完成传输","請先完成傳輸"};
constexpr Words noData{"Waiting for PC status","PCの情報を待機中","PC 상태 대기 중","正在等待电脑状态","等待電腦狀態中"};
constexpr Words recenter{"Hold still as you press R to center.","Rを押す瞬間の姿勢を基準にします。","R을 누를 때 본체를 고정하세요.","按 R 时请保持静止以校准。","按 R 時請保持靜止以校正。"};
}
}
