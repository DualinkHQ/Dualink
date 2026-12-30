# Dualink

[English](README.md) · [日本語](README.ja.md) · **한국어** · [简体中文](README.zh-CN.md) · [繁體中文](README.zh-TW.md) · [Français](README.fr.md)

[공식 사이트](https://dualink.riyo.me/ko/) · [빌드 결과](https://github.com/DualinkHQ/Dualink/actions) · [다운로드](https://github.com/DualinkHQ/Dualink/releases)

Dualink는 **무료 오픈 소스 앱**입니다. 같은 네트워크에서 3DS의 두 화면을 PC로 보거나 3DS를 무선 터치패드와 컨트롤러로 사용할 수 있습니다. Nintendo와는 독립적인 프로젝트입니다.

[다운로드 페이지](https://dualink.riyo.me/ko/download/)에서 Windows x64용 설치 파일과 3DS용 파일을 받으세요. HOME 메뉴에서 실행하려면 CIA를, Homebrew Launcher를 사용한다면 3DSX를 선택하세요. Windows 설치 프로그램에서 **한국어**를 선택하면 초기 설정 화면도 한국어로 열립니다.

[검증 기록](docs/verification.md) · [통신 규격](docs/wire.md)

## 시작하기

1. 같은 로컬 네트워크에서 [Windows용 Dualink](docs/install.md)와 [3DS용 Dualink](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md)를 실행합니다.
2. 3DS에서 **PC로 게임 보기**를 선택하고 HOME 메뉴에서 게임을 실행하세요. PC에서 3DS 미러링를 열면 페어링한 기기의 IP 주소가 자동으로 입력됩니다. 처음 연결할 때도 IP 주소만 입력하면 PIN 없이 시청할 수 있습니다. 게임 화면을 보려면 Luma3DS v13 이상과 3GX 로더가 필요합니다. PC에서 게임을 조작하려면 3DS의 Rosalina에서 InputRedirection을 켜고 뷰어에서 F8을 누르세요.
3. **3DS로 PC 조작하기**. 양쪽에서 **PC 조작**을 선택합니다. 처음 연결할 때는 PC에 표시된 네 자리 PIN을 3DS에 입력하고 PC에서 연결을 승인합니다. 승인 후 선택한 화면의 공유가 시작됩니다. PC 입력과 오디오는 각각 허용할 수 있습니다. Ctrl+Shift+F12로 모든 세션을 중지합니다.
4. NTR 및 Luma 통신은 암호화되지 않습니다. 신뢰할 수 있는 로컬 네트워크에서 사용하고 포트를 인터넷에 노출하지 마세요.

## 3DS 미러링와 PC 원격 제어

**3DS 미러링**의 [3D 기기 보기](docs/console.md)에서 6개 모델 중 하나를 선택하고 외장과 내장 색상, 화면 각도를 조절할 수 있습니다. Esc 또는 F11로 전체 화면을 종료합니다. 기기만 표시하는 창은 오른쪽 버튼으로 드래그해 이동하고 휠로 크기를 바꿉니다.

PC 원격 제어에서는 연결 전에 공유할 화면을 선택합니다. 3DS에서 화면 전체 맞춤, 화면 채우기, 확대, 포인터 따라가기 및 위치 이동을 사용할 수 있습니다. PC에서 모니터 전환을 허용하면 3DS에서 공유 중인 모니터를 바꿀 수 있습니다. 창이나 영역을 공유할 때는 이 전환이 적용되지 않습니다.

저지연 모드는 기본으로 켜져 있습니다. 최대 60fps를 목표로 PC가 압축을 조정합니다. 공유 중 전송 및 디코딩 속도를 비교할 수 있습니다. 프레임 왕복 시간은 화면 갱신 시간을 제외한 인코딩, 전송, 디코딩, 응답 시간을 포함합니다. 화질과 상한을 직접 조정하려면 저지연 모드를 끄세요.

컨트롤러 화면에서는 3D 모델의 버튼을 선택해 PC 키를 지정합니다. 단축키 패널에는 두 페이지가 있습니다. 파일 전송 화면에서 PC의 공유 폴더를 선택하고 파일을 끌거나 전송 버튼을 사용하세요. 공유 대상은 해당 폴더 바로 아래의 항목입니다. 기기마다 페어링 정보, IP 주소, 본체 색상과 공유 폴더가 저장됩니다.

## 설치, 업데이트 및 언어

Windows 초기 설정에는 표시 언어, 자동 업데이트, 로그인 시 시작, 바탕 화면 바로가기와 알림 영역으로 닫기 옵션이 있습니다. 알림 영역에 있을 때도 활성 세션은 계속됩니다. 자동 업데이트는 파일을 백그라운드에서 받고 앱을 종료할 때 적용합니다. 업데이트 정보에는 Dualink 서명이 포함됩니다. Windows 설치 프로그램에는 Authenticode 서명이 없습니다.

3DS 홈의 **업데이트**에서 검증된 CIA나 3DSX를 설치할 수 있습니다. 업데이트 확인에 쓰는 시간은 연결된 PC와 동기화하거나 수동으로 조정할 수 있습니다. [업데이트 및 복구 안내](docs/updates.md)를 참고하세요.

PC 설정 또는 3DS의 홈 화면과 설정에서 English, 日本語, 한국어, 简体中文, 繁體中文, Français를 선택할 수 있습니다. 각 기기에 언어가 따로 저장됩니다. PC 홈에서는 방향 키와 Enter를 사용할 수 있습니다. 애니메이션 설정에서 움직이는 배경과 화면 전환을 끌 수 있습니다. [CJK 글꼴](licenses/Noto.txt)과 [글꼴 갱신 방법](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md#display-language)도 제공됩니다.

## 호환성

| 환경 | 지원 및 요구 사항 |
| --- | --- |
| New 3DS 계열과 New 2DS XL | JPEG, 실험적인 MVD H.264 디코딩, 기기에서 지원하는 추가 조작 |
| 기존 3DS 계열과 2DS | JPEG와 컨트롤러 모드. 게임 스트리밍은 런타임과 게임에 따라 달라집니다. |
| Windows 11 x64 | MSVC, Qt Quick, WASAPI 루프백. 관리자 권한 없이 실행된 앱에는 SendInput으로 입력합니다. |
| macOS 13 이상 | 화면 기록 및 손쉬운 사용 권한이 필요합니다. 빌드는 서명되지 않았습니다. |
| Linux | X11/XTest 입력, PulseAudio 모니터, 선택 사항인 uinput. Wayland 캡처는 포털에 따라 달라지며 XTest 입력은 비활성화됩니다. |

앱은 드라이버를 설치하지 않습니다. Windows의 가상 게임패드 기능은 이미 설치된 ViGEm을 선택적으로 사용합니다. DS, DSiWare 및 GBA 호환 모드는 3DS 미러링의 지원 범위에 포함되지 않습니다.

## 빌드

Windows x64에서는 PowerShell 7, Visual Studio Desktop C++, Windows SDK, Python 3.10 이상, CMake 3.28 이상, Ninja 및 Qt 6.8.3 MSVC 2022 x64가 필요합니다. 저장소 루트에서 실행합니다.

```powershell
./scripts/setup.ps1
./scripts/build.ps1
./scripts/check.ps1
./scripts/dev.ps1
./scripts/package.ps1
```

다른 데스크톱 OS에서는 `CMAKE_PREFIX_PATH`에 Qt 경로를 지정하고 `cmake --preset desktop`, `cmake --build --preset desktop`, `ctest --preset desktop`, `cmake --install out/pc`를 실행합니다. Linux에는 X11, Xtst, PulseAudio 개발 패키지가 필요합니다. [CI 설정](https://github.com/DualinkHQ/Dualink/blob/main/.github/workflows/desktop.yml)을 참고하세요. 3DS는 [별도의 devkitARM 환경](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md)에서 빌드합니다. Windows의 WSL 빌드에는 `./apps/3ds/build.ps1`을 사용합니다.

[3DS 미러링](docs/viewer.md) · [3DS 검증](docs/3ds-verification.md) · [타사 라이선스](licenses)

PC 앱과 공용 통신 코드는 [MIT](LICENSE), 3DS 앱은 [GPL-2.0-only](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/LICENSING.md)입니다.
