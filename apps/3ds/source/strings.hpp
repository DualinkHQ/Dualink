// SPDX-License-Identifier: GPL-2.0-only
#pragma once
#include <string>

namespace pad {
// The language order is also used in the reserved byte of DL1 settings.
enum class Language : unsigned char { English, Japanese, Korean, Simplified, Traditional, French, Count };
constexpr const char *languageNames[] = {"English","日本語","한국어","简体中文","繁體中文","Français"};
constexpr int languageCount = static_cast<int>(Language::Count);
static_assert(sizeof languageNames / sizeof *languageNames == languageCount);

constexpr Language storedLanguage(unsigned flags, unsigned selection) {
    if (selection >= 2 && selection < languageCount) return static_cast<Language>(selection);
    return flags & 1 ? Language::Japanese : Language::English;
}

struct Words {
    const char *en, *ja, *ko, *zh, *tw, *fr;
    constexpr const char *operator()(Language language) const {
        switch (language) {
        case Language::Japanese: return ja;
        case Language::Korean: return ko;
        case Language::Simplified: return zh;
        case Language::Traditional: return tw;
        case Language::French: return fr;
        default: return en;
        }
    }
};
namespace word {
constexpr Words controlPC{"Control PC","PCを操作する","PC 조작","控制电脑","控制電腦","Contrôler le PC"};
constexpr Words pcSubtitle{"Touchpad, panel and files","タッチパッド・パネル・ファイル","터치패드 · 패널 · 파일","触控板、面板和文件","觸控板、面板與檔案","Pavé tactile, raccourcis et fichiers"};
constexpr Words ways{"Choose a mode","使い方を選択","모드 선택","选择模式","選擇模式","Choisissez un mode"};
constexpr Words onPc{"Use this system to control your computer.","この本体からPCをリモート操作します。","이 기기로 PC를 원격 조작합니다.","使用本机远程控制电脑。","使用本機遠端控制電腦。","Contrôlez votre PC depuis cette console."};
constexpr Words back{"Back","戻る","뒤로","返回","返回","Retour"};
constexpr Words playPC{"Play on PC","ゲームを映す","PC로 게임 보기","投屏到电脑","投放到電腦","Afficher sur PC"};
constexpr Words gameSubtitle{"View both screens on your PC","上下画面をPCに表示","두 화면을 PC로 보기","在电脑上显示双屏","在電腦上顯示雙螢幕","Les deux écrans sur votre PC"};
constexpr Words reboot{"Restart console","本体を再起動","본체 다시 시작","重启主机","重新啟動主機","Redémarrer la console"};
constexpr Words gameState[] = {
    {"","","","","",""},
    {"Preparing to stream…","配信の準備中…","스트리밍 준비 중…","正在准备投屏…","正在準備投放…","Préparation de la diffusion…"},
    {"Starting…","起動中…","시작 중…","正在启动…","正在啟動…","Démarrage…"},
    {"Returning to HOME","HOMEメニューに戻ります","HOME 메뉴로 돌아갑니다","正在返回 HOME 菜单","正在返回 HOME 選單","Retour au menu HOME"},
    {"Could not write to the SD card","SDカードに書き込めません","SD 카드에 쓸 수 없습니다","无法写入 SD 卡","無法寫入 SD 卡","Écriture impossible sur la carte SD"},
    {"Could not start streaming","配信を開始できません","스트리밍을 시작할 수 없습니다","无法开始投屏","無法開始投放","Impossible de lancer la diffusion"},
    {"Restart the console","本体を再起動してください","본체를 다시 시작하세요","请重启主机","請重新啟動主機","Redémarrez la console"}
};
constexpr Words keepOpenWhileStarting{"Keep the system open and the SD card inserted.","本体を開いたまま、SDカードを抜かずにお待ちください。","본체를 닫거나 SD 카드를 빼지 마세요.","请勿合上主机或取出 SD 卡。","請勿闔上主機或取出 SD 卡。","Gardez la console ouverte et laissez la carte SD en place."};
constexpr Words startFromHome{"Start your game from HOME.","HOMEメニューからゲームを起動してください。","HOME 메뉴에서 게임을 시작하세요.","请从 HOME 菜单启动游戏。","請從 HOME 選單啟動遊戲。","Lancez le jeu depuis le menu HOME."};
constexpr Words checkCard{"Check the SD card and free space, then retry.","SDカードの空き容量を確認して、もう一度お試しください。","SD 카드와 여유 공간을 확인하고 다시 시도하세요.","请检查 SD 卡及剩余空间后重试。","請檢查 SD 卡與剩餘空間後再試。","Vérifiez la carte SD et l’espace libre, puis réessayez."};
constexpr Words checkLoader{"Check the 3GX loader in Luma3DS v13 or later.","Luma3DS v13以降の3GXローダーを確認してください。","Luma3DS v13 이상의 3GX 로더를 확인하세요.","请检查 Luma3DS v13 或更新版本的 3GX 加载器。","請檢查 Luma3DS v13 或更新版本的 3GX 載入器。","Vérifiez le chargeur 3GX de Luma3DS v13 ou version ultérieure."};
constexpr Words afterRestart{"Reopen Dualink after restarting.","再起動後にDualinkを開き直してください。","재시작 후 Dualink를 다시 여세요.","重启后请重新打开 Dualink。","重新啟動後請再開啟 Dualink。","Rouvrez Dualink après le redémarrage."};
constexpr Words state[] = {
    {"Choose your PC","接続先を選択","PC 선택","选择电脑","選擇電腦","Choisissez votre PC"},
    {"Connecting…","接続中…","연결 중…","正在连接…","連線中…","Connexion…"},
    {"Checking PIN…","認証中…","PIN 확인 중…","正在验证 PIN…","正在驗證 PIN…","Vérification du code PIN…"},
    {"Approve on your PC","PCで接続を許可してください","PC에서 허용하세요","请在电脑上允许连接","請在電腦上允許連線","Autorisez la connexion sur le PC"},
    {"Connected","接続中","연결됨","已连接","已連線","Connecté"},
    {"Cannot reach the PC","PCに接続できません","PC 연결 실패","无法连接电脑","無法連接電腦","PC inaccessible"},
    {"Check or renew your PIN","PINを確認・再発行してください","PIN 확인 또는 재발급","请检查或更新 PIN","請檢查或更新 PIN","Vérifiez ou renouvelez le code PIN"},
    {"PC timed out","タイムアウトしました","PC 응답 시간 초과","电脑响应超时","電腦回應逾時","Le PC ne répond pas"},
    {"Connection closed","接続が終了しました","연결 종료","连接已断开","連線已中斷","Connexion fermée"},
    {"Incompatible data","データの形式が違います","호환되지 않는 데이터","数据格式不兼容","資料格式不相容","Données incompatibles"},
    {"Link overloaded","通信が混雑しています","통신 혼잡","网络拥堵","網路壅塞","Connexion saturée"}
};
constexpr Words files[] = {
    {"Tap a file to select","ファイルを選択","파일을 눌러 선택하세요","点击选择文件","點選檔案","Touchez un fichier pour le sélectionner"},
    {"Waiting…","待機中…","대기 중…","等待中…","等待中…","En attente…"},
    {"Transferring","転送中","전송 중","正在传输","傳輸中","Transfert en cours"},
    {"Saved on SD","SDに保存しました","SD에 저장됨","已保存到 SD 卡","已儲存到 SD 卡","Enregistré sur la carte SD"},
    {"Saved on PC","PCに保存しました","PC에 저장됨","已保存到电脑","已儲存到電腦","Enregistré sur le PC"},
    {"Cancelled or refused","中止・許可されていません","취소 또는 거부됨","已取消或拒绝","已取消或拒絕","Transfert annulé ou refusé"},
    {"File rejected","ファイルを拒否しました","파일 거부됨","文件被拒绝","檔案被拒絕","Fichier refusé"},
    {"Check free space","空き容量を確認してください","여유 공간 확인","请检查剩余空间","請檢查剩餘空間","Vérifiez l’espace libre"},
    {"Name already exists","同名のファイルがあります","같은 이름이 있습니다","名称已存在","名稱已存在","Ce nom existe déjà"},
    {"Digest mismatch","検証に失敗しました","파일 검증 실패","文件校验失败","檔案驗證失敗","Échec de la vérification du fichier"},
    {"Cannot read SD","SDを読めません","SD 읽기 실패","无法读取 SD 卡","無法讀取 SD 卡","Lecture de la carte SD impossible"},
    {"Transfer failed","転送に失敗しました","전송 실패","传输失败","傳輸失敗","Échec du transfert"}
};
constexpr Words tabs[] = {
    {"Pad","パッド","패드","触控板","觸控板","Pavé"},
    {"Panel","パネル","패널","面板","面板","Raccourcis"},
    {"Files","ファイル","파일","文件","檔案","Fichiers"},
    {"Settings","設定","설정","设置","設定","Paramètres"},
    {"View","表示","화면","显示","顯示","Vue"}};
constexpr Words fit{"Fit","全体","전체","完整","完整","Ajuster"};
constexpr Words fill{"Fill","拡大表示","채우기","铺满","填滿","Remplir"};
constexpr Words follow{"Follow","追従","따라가기","跟随","跟隨","Suivi"};
constexpr Words manual{"Manual","手動","수동","手动","手動","Manuel"};
constexpr Words window{"Window","ウィンドウ","창","窗口","視窗","Fenêtre"};
constexpr Words allowSwitch{"Allow monitor switching on PC","PCでモニター切替を許可","PC에서 모니터 전환 허용","请在电脑上允许切换显示器","請在電腦上允許切換螢幕","Autorisez le changement d’écran sur le PC"};
constexpr Words upgrade{"Update Dualink on the PC","PC版を更新してください","PC 앱을 업데이트하세요","请更新电脑版","請更新電腦版","Mettez Dualink à jour sur le PC"};
constexpr Words shareVideo{"Enable picture sharing on PC","PC側で「映像を共有」をオンにします","PC에서 화면 공유를 켜세요","请在电脑上启用共享画面","請在電腦上啟用分享畫面","Activez le partage d’écran sur le PC"};
constexpr Words moveView{"Move view","表示位置","화면 이동","移动画面","移動畫面","Déplacer la vue"};
constexpr Words unavailable{"Wi-Fi services unavailable","通信サービスを利用できません","Wi-Fi를 사용할 수 없습니다","Wi-Fi 服务不可用","無法使用 Wi-Fi 服務","Wi-Fi indisponible"};
constexpr Words listen{"Start listening in Dualink on your PC.","PCのDualinkで待ち受けを開始します。","PC의 Dualink에서 연결 대기를 시작하세요.","在电脑的 Dualink 中开始监听。","請在電腦的 Dualink 開始監聽。","Lancez l’écoute dans Dualink sur votre PC."};
constexpr Words verify{"Use a trusted LAN. Check the PC address.","信頼できるLANでPCのIPを確認します。","신뢰하는 LAN에서 PC의 IP를 확인하세요.","请在可信局域网中检查电脑 IP。","請在可信任的區域網路檢查電腦 IP。","Utilisez un réseau local fiable et vérifiez l’adresse IP du PC."};
constexpr Words discover{"Find PCs on LAN","LAN内を検索","LAN에서 PC 찾기","搜索局域网电脑","搜尋區域網路電腦","Rechercher des PC"};
constexpr Words discoveryOn{"Searching…","検索中…","검색 중…","正在搜索…","搜尋中…","Recherche…"};
constexpr Words retryPC{"Retry","再試行","다시 시도","重试","再試一次","Réessayer"};
constexpr Words choose{"Pair","ペア設定","페어링","配对","配對","Associer"};
constexpr Words enterIP{"Enter IP","IP入力","IP 입력","输入 IP","輸入 IP","Saisir l’IP"};
constexpr Words enterKey{"Enter the 4-digit PIN shown on the PC","PCに表示された4桁のPINを入力","PC에 표시된 4자리 PIN 입력","输入电脑显示的 4 位 PIN","輸入電腦顯示的 4 位數 PIN","Code PIN à 4 chiffres affiché sur le PC"};
constexpr Words privateIP{"Enter a private IPv4 address","LAN内のIPv4アドレスを入力","로컬 IPv4 주소 입력","输入局域网 IPv4 地址","輸入區域網路 IPv4 位址","Saisissez une adresse IPv4 privée"};
constexpr Words wrongKey{"Enter exactly 4 digits","0～9の数字を4桁入力","숫자 4자리를 입력하세요","请输入 4 位数字","請輸入 4 位數字","Saisissez exactement 4 chiffres"};
constexpr Words waitKey{"Request a fresh PIN on the PC.","PCでPINを発行します。","PC에서 새 PIN을 발급받으세요.","请在电脑上获取新 PIN。","請在電腦上取得新 PIN。","Demandez un nouveau code PIN sur le PC."};
constexpr Words notSaved{"Cannot save settings on the SD card","SDに設定を保存できません","SD 카드에 설정을 저장할 수 없습니다","无法将设置保存到 SD 卡","無法將設定儲存到 SD 卡","Impossible d’enregistrer les paramètres sur la carte SD"};
constexpr Words reconnect{"Reconnect","再接続","다시 연결","重新连接","重新連線","Se reconnecter"};
constexpr Words retry{"Retry","再試行","다시 시도","重试","再試一次","Réessayer"};
constexpr Words forget{"Forget PC","登録解除","등록 해제","移除电脑","移除電腦","Oublier le PC"};
constexpr Words confirmForget{"Forget this PC?","登録解除しますか？","해제할까요?","移除此电脑？","移除此電腦？","Oublier ce PC ?"};
constexpr Words unpaired{"Revoke access on the PC too.","PC側でも許可を取り消してください。","PC에서도 접근 권한을 해제하세요.","请同时在电脑上撤销授权。","請同時在電腦上撤銷授權。","Révoquez aussi l’accès sur le PC."};
constexpr Words cancel{"Cancel","中止","취소","取消","取消","Annuler"};
constexpr Words saved{"Saved PC","登録済みPC","등록된 PC","已配对电脑","已配對電腦","PC enregistré"};
constexpr Words waiting{"No video yet. Check sharing on your PC.","映像待ち。PC側の共有を確認してください。","영상 대기 중. PC 공유 설정을 확인하세요.","正在等待画面。请检查电脑共享设置。","正在等待畫面。請檢查電腦分享設定。","Pas d’image. Vérifiez le partage sur le PC."};
constexpr Words control{"Controller & panel","コントローラーとパネル","컨트롤러와 패널","控制器和面板","控制器與面板","Manette et raccourcis"};
constexpr Words remote{"PC remote","PCリモート","PC 리모컨","远程控制","遠端控制","PC à distance"};
constexpr Words release{"START + SELECT   Disconnect","START + SELECT   切断","START + SELECT   연결 끊기","START + SELECT   断开连接","START + SELECT   中斷連線","START + SELECT   Déconnexion"};
constexpr Words exit{"START   Exit","START   終了","START   종료","START   退出","START   結束","START   Quitter"};
constexpr Words disconnected{"Disconnected. Reconnect when ready.","切断しました。再接続できます。","연결이 끊겼습니다. 다시 연결할 수 있습니다.","已断开，随时可以重新连接。","已中斷，隨時可以重新連線。","Déconnexion. Vous pouvez vous reconnecter."};
constexpr Words tap{"Tap to click","タップでクリック","탭하여 클릭","轻触点击","輕觸點選","Touchez pour cliquer"};
constexpr Words move{"Slide to move","なぞって移動","밀어서 이동","滑动移动","滑動移動","Glissez pour déplacer le pointeur"};
constexpr Words wheel{"Scroll","スクロール","스크롤","滚动","捲動","Défiler"};
constexpr Words drag{"Drag","ドラッグ","드래그","拖动","拖曳","Glisser"};
constexpr Words releaseDrag{"Drop","ドロップ","놓기","放开","放開","Déposer"};
constexpr Words left{"Left","左","왼쪽","左键","左鍵","Gauche"};
constexpr Words right{"Right","右","오른쪽","右键","右鍵","Droite"};
constexpr Words type{"Type","文字入力","입력","输入","輸入","Saisir"};
constexpr Words write{"Send text to the PC","PCへ文字を送る","PC로 텍스트 보내기","向电脑发送文字","傳送文字到電腦","Envoyer du texte au PC"};
constexpr Words gyro{"Hold R for gyro","R長押しでジャイロ","R을 길게 눌러 자이로","按住 R 使用陀螺仪","按住 R 使用陀螺儀","Maintenez R pour le gyro"};
constexpr Words noGyro{"Gyro unavailable","ジャイロ利用不可","자이로 사용 불가","陀螺仪不可用","無法使用陀螺儀","Gyro indisponible"};
constexpr Words gyroOff{"Gyro off","ジャイロ停止","자이로 꺼짐","陀螺仪已关闭","陀螺儀已關閉","Gyro désactivé"};
constexpr Words profile{"Profile","プロファイル","프로필","配置","設定檔","Profil"};
constexpr Words audioOn{"Sound on","音声オン","소리 켜짐","声音已开启","聲音已開啟","Son activé"};
constexpr Words mute{"Muted","消音","음소거","静音","靜音","Muet"};
constexpr Words noSound{"DSP unavailable","音声利用不可","DSP 사용 불가","DSP 不可用","無法使用 DSP","DSP indisponible"};
constexpr Words disconnect{"Disconnect","切断する","연결 끊기","断开连接","中斷連線","Déconnexion"};
constexpr Words download{"Save to SD","SDへ保存","SD에 저장","保存到 SD 卡","儲存到 SD 卡","Enregistrer sur la carte SD"};
constexpr Words upload{"Send to PC","PCへ送る","PC로 보내기","发送到电脑","傳送到電腦","Envoyer au PC"};
constexpr Words update{"Refresh","更新","새로 고침","刷新","重新整理","Actualiser"};
constexpr Words off{"Off","オフ","꺼짐","关闭","關閉","Désactivé"};
constexpr Words empty{"No files to show","表示できるファイルなし","표시할 파일 없음","没有可显示的文件","沒有可顯示的檔案","Aucun fichier à afficher"};
constexpr Words disable{"Stop input","入力を停止","입력 중지","停止输入","停止輸入","Suspendre les commandes"};
constexpr Words enable{"Resume input","入力を再開","입력 재개","恢复输入","恢復輸入","Reprendre les commandes"};
constexpr Words stopped{"Input paused","入力停止中","입력 일시 정지","输入已暂停","輸入已暫停","Commandes suspendues"};
constexpr Words updates{"Updates","本体アプリ更新","업데이트","检查更新","檢查更新","Mises à jour"};
constexpr Words autoOn{"Auto update   ON","自動更新　オン","자동 업데이트 켜짐","自动更新　开启","自動更新　開啟","Mises à jour auto activées"};
constexpr Words autoOff{"Auto update   OFF","自動更新　オフ","자동 업데이트 꺼짐","自动更新　关闭","自動更新　關閉","Mises à jour auto désactivées"};
constexpr Words checkUpdate{"Check for updates","更新を確認","업데이트 확인","检查更新","檢查更新","Rechercher des mises à jour"};
constexpr Words install{"Install update","更新を適用","업데이트 설치","安装更新","安裝更新","Installer la mise à jour"};
constexpr Words keepOpen{"Keep the system open and powered on.","本体を開いたまま電源を切らずにお待ちください。","본체를 열고 전원을 유지하세요.","请勿合上主机或关闭电源。","請勿闔上主機或關閉電源。","Gardez la console ouverte et allumée."};
constexpr Words later{"Later","あとで","나중에","稍后","稍後","Plus tard"};
constexpr Words closeApp{"Exit Dualink","Dualinkを終了","Dualink 종료","退出 Dualink","結束 Dualink","Quitter Dualink"};
constexpr Words setClock{"Set update clock (UTC)","更新用の日時を合わせる（日本時間）","업데이트 시각 설정 (UTC)","设置更新时间 (UTC)","設定更新時間 (UTC)","Régler l’horloge des mises à jour (UTC)"};
constexpr Words clockHint{"UTC YYYYMMDDhhmm","日本時間を12桁で入力 例 202612311830","UTC YYYYMMDDhhmm","UTC 年月日时分 12位","UTC 年月日時分 12位","UTC AAAAMMJJhhmm"};
constexpr Words invalidTime{"Invalid date or time","日時が正しくありません","잘못된 시각","日期或时间有误","日期或時間錯誤","Date ou heure incorrecte"};
constexpr Words clockHelp{"Connect to the PC to sync time","PCリモート接続でも日時を同期できます","PC 연결 시 시각 동기화","连接电脑可同步时间","連接電腦可同步時間","Connectez-vous au PC pour synchroniser l’heure"};
constexpr Words updateStates[]={
    {"Check GitHub Releases","GitHub Releasesで更新を確認","GitHub Releases 확인","检查 GitHub Releases","檢查 GitHub Releases","Consulter les versions sur GitHub"},
    {"Checking…","更新を確認中…","확인 중…","正在检查…","正在檢查…","Vérification…"},
    {"Up to date","最新版です","최신 버전입니다","已是最新版","已是最新版","À jour"},
    {"No published update","公開中の更新はありません","공개된 업데이트 없음","暂无更新","暫無更新","Aucune mise à jour publiée"},
    {"Downloading…","ダウンロード中…","다운로드 중…","正在下载…","正在下載…","Téléchargement…"},
    {"Verified update ready","検証済みの更新があります","검증된 업데이트 준비 완료","更新验证成功","更新驗證成功","Mise à jour vérifiée et prête à installer"},
    {"Installing…","更新を適用中…","설치 중…","正在安装…","正在安裝…","Installation…"},
    {"Updated. Relaunch Dualink.","更新しました。アプリを開き直してください。","설치 완료. 앱을 다시 여세요.","更新完成。请重新打开应用。","更新完成。請重新開啟應用程式。","Mise à jour installée. Relancez Dualink."},
    {"Download interrupted","ダウンロードが中断されました","다운로드 중단","下载中断","下載中斷","Téléchargement interrompu"},
    {"Update verification failed","更新データの検証に失敗しました","업데이트 검증 실패","更新验证失败","更新驗證失敗","Échec de la vérification de la mise à jour"},
    {"Check SD card and free space","SDカードと空き容量を確認してください","SD 카드와 여유 공간 확인","请检查 SD 卡和剩余空间","請檢查 SD 卡與剩餘空間","Vérifiez la carte SD et l’espace libre"},
    {"Installation failed","インストールできませんでした","설치 실패","安装失败","安裝失敗","Échec de l’installation"},
    {"Check the title or launch path","タイトルと起動先を確認してください","타이틀 및 실행 경로 확인","请检查软件和启动路径","請檢查軟體與啟動路徑","Vérifiez le titre ou le chemin de lancement"},
    {"DNS lookup failed","DNSで接続先を検索できません","DNS 조회 실패","DNS 解析失败","DNS 解析失敗","Échec de la résolution DNS"},
    {"Cannot connect to GitHub","GitHubに接続できません","GitHub 연결 실패","无法连接 GitHub","無法連線到 GitHub","Connexion à GitHub impossible"},
    {"Check the update clock","証明書の有効期間外です。日時を確認","업데이트 시각 확인","请检查更新时间","請檢查更新時間","Vérifiez l’horloge des mises à jour"},
    {"Certificate not trusted","サーバー証明書を確認できません","인증서 확인 실패","证书验证失败","憑證驗證失敗","Certificat non approuvé"},
    {"TLS connection failed","TLS接続に失敗しました","TLS 연결 실패","TLS 连接失败","TLS 連線失敗","Échec de la connexion TLS"},
    {"Unexpected server response","配布ファイルの応答が不正です","서버 응답 오류","服务器响应异常","伺服器回應異常","Réponse inattendue du serveur"}
};
constexpr Words languages{"Language","表示言語","언어","语言","語言","Langue"};
constexpr Words newKey{"Pair again","再ペア設定","다시 페어링","重新配对","重新配對","Associer à nouveau"};
constexpr Words controls{"A  Confirm    B  Back","A  決定    B  戻る","A  확인    B  뒤로","A  确认    B  返回","A  確認    B  返回","A  Confirmer    B  Retour"};
constexpr Words filesHere{"SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/","SD   /3ds/Dualink/Files/"};
constexpr Words onlyCode{"Connect only to a PC you trust.","ご自身のPCにのみ接続します。","신뢰하는 PC에만 연결하세요.","仅连接可信的电脑。","僅連接可信任的電腦。","Connectez-vous uniquement à un PC de confiance."};
constexpr Words busy{"Finish the transfer first","転送終了をお待ちください","먼저 전송을 완료하세요","请先完成传输","請先完成傳輸","Attendez la fin du transfert"};
constexpr Words noData{"Waiting for PC status","PCの情報を待機中","PC 상태 대기 중","正在等待电脑状态","等待電腦狀態中","En attente de l’état du PC"};
constexpr Words recenter{"Hold still as you press R to center.","Rを押す瞬間の姿勢を基準にします。","R을 누를 때 본체를 고정하세요.","按 R 时请保持静止以校准。","按 R 時請保持靜止以校正。","Pour centrer, maintenez la console immobile et appuyez sur R."};
}
}
