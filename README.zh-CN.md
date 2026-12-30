# Dualink

[English](README.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · **简体中文** · [繁體中文](README.zh-TW.md) · [Français](README.fr.md)

[官方网站](https://dualink.riyo.me/zh-cn/) · [构建结果](https://github.com/DualinkHQ/Dualink/actions) · [下载](https://github.com/DualinkHQ/Dualink/releases)

Dualink 是一款**免费开源**的应用。你可以在 PC 上看到 3DS 的上下屏，也可以把 3DS 当作无线触控板或手柄。两台设备需要连接到同一个可信局域网。本项目独立于任天堂。

从[下载页](https://dualink.riyo.me/zh-cn/download/)获取 Windows x64 安装程序和 3DS 版。在 HOME 菜单启动请选择 CIA，使用 Homebrew Launcher 请选择 3DSX。Windows 首次设置时默认显示英语，在 **Language** 中选择 **简体中文** 即可切换。

[验证记录](docs/verification.md) · [通信协议](docs/wire.md)

## 开始使用

1. 将两台设备连到同一个可信局域网，启动 [Windows 版 Dualink](docs/install.md)和 [3DS 版 Dualink](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md)。
2. 在 3DS 上选择**投屏到电脑**，从 HOME 菜单启动游戏，再在 PC 上打开3DS 投屏。已配对主机的 IP 地址会自动填入，也可以手动输入 IP 地址，无需 PIN。投屏需要 Luma3DS v13 或更高版本和 3GX 加载器。要用 PC 操作游戏，请在 3DS 的 Rosalina 菜单中启用 InputRedirection，然后在查看器中按 F8。
3. **用 3DS 操作 PC**。在两台设备上选择**控制电脑**。首次连接时，在 3DS 输入 PC 显示的四位 PIN，再到 PC 上批准连接。获准后会自动共享所选屏幕。PC 操作和音频可分别授权。按 Ctrl+Shift+F12 停止所有会话。
4. NTR 和 Luma 的通信未经加密。请在可信局域网中使用，避免将端口暴露到互联网。

## 3DS 投屏与 PC 远程控制

在3DS 投屏的 [3D 主机视图](docs/console.md)中，可以选择六种机型之一，并调整外壳、内侧的颜色及上盖角度。按 Esc 或 F11 退出全屏。仅显示主机的窗口可以用鼠标右键拖动，用滚轮调整大小。

连接前可选择要共享的屏幕。3DS 上可设置完整显示、填满屏幕、缩放、跟随指针或手动移动画面。在 PC 端允许切换显示器后，可以用 3DS 切换当前共享的整块显示器。共享窗口或选定区域时无法使用此切换功能。

默认启用低延迟模式。PC 会自动调整压缩，以最高 60 fps 为目标。共享时可以查看发送与解码帧率。帧往返时间包含编码、传输、解码和回复时间，屏幕刷新时间单独计算。要手动设置画质和帧率上限，可关闭低延迟模式。

可在控制器页面点击 3D 主机上的按键来分配 PC 按键。快捷操作面板有两页。文件页面可选择 PC 共享文件夹，通过拖放或传输按钮发送文件。共享范围限于该文件夹的直接子项。配对资料、IP 地址、机身配色和共享文件夹会按设备保存。

## 安装、更新与语言

Windows 初始设置可选择语言、自动更新、登录时启动、桌面快捷方式及关闭时隐藏到系统托盘。隐藏到托盘后，正在使用的会话会继续运行。自动更新在后台下载，退出应用时安装。更新清单具有 Dualink 项目签名。Windows 安装程序未使用 Authenticode 签名。

在 3DS 主菜单中选择**检查更新**后，可以安装通过验证的 CIA 或替换正在使用的 3DSX。更新检查所用的时间可和已连接的 PC 同步，也可手动校准。参阅[更新和恢复说明](docs/updates.md)。

PC 的设置页面以及 3DS 主菜单或设置页面中，都可以选择 English、日本語、한국어、简体中文或繁體中文。每台设备会分别保存所选语言。PC 主界面支持方向键和 Enter。可以在设置中关闭移动背景和过渡动画。另请参阅 [CJK 字体许可](licenses/Noto.txt)和[字体更新说明](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md#display-language)。

## 兼容性

| 平台 | 支持情况与条件 |
| --- | --- |
| New 3DS 系列及 New 2DS XL | JPEG、实验性的 MVD H.264 解码，以及机身支持的额外操作 |
| 初代 3DS 系列及 2DS | JPEG 与手柄模式。串流取决于运行环境和游戏。 |
| Windows 11 x64 | MSVC、Qt Quick、WASAPI 回环。SendInput 用于非提权程序。 |
| macOS 13 或更新版本 | 需要屏幕录制和辅助功能权限。构建未签名。 |
| Linux | X11/XTest 输入、PulseAudio 监听源，可选 uinput。Wayland 捕获依赖门户，XTest 输入不可用。 |

应用不会安装驱动。Windows 的虚拟手柄功能可选用已安装的 ViGEm。3DS 投屏的支持范围不包含 DS、DSiWare 和 GBA 兼容模式。

## 构建

Windows x64 需要 PowerShell 7、Visual Studio 桌面 C++、Windows SDK、Python 3.10 或更新版本、CMake 3.28 或更新版本、Ninja 及 Qt 6.8.3 MSVC 2022 x64。在仓库根目录执行以下命令。

```powershell
./scripts/setup.ps1
./scripts/build.ps1
./scripts/check.ps1
./scripts/dev.ps1
./scripts/package.ps1
```

其他 PC 系统需将 `CMAKE_PREFIX_PATH` 指向 Qt，再依次执行 `cmake --preset desktop`、`cmake --build --preset desktop`、`ctest --preset desktop`、`cmake --install out/pc`。Linux 需要 X11、Xtst 和 PulseAudio 开发包。具体依赖见 [CI 配置](https://github.com/DualinkHQ/Dualink/blob/main/.github/workflows/desktop.yml)。3DS 版需在[独立的 devkitARM 环境](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/README.md)中构建。Windows 下可用 `./apps/3ds/build.ps1` 通过 WSL 构建。

[3DS 投屏](docs/viewer.md) · [3DS 验证](docs/3ds-verification.md) · [第三方许可](licenses)

PC 应用和共用通信代码采用 [MIT](LICENSE)，3DS 应用采用 [GPL-2.0-only](https://github.com/DualinkHQ/Dualink/blob/main/apps/3ds/LICENSING.md)。
