# Dualink handheld components

This software is based in part on the work of the Independent JPEG Group.

| Component | Terms and source |
| --- | --- |
| libctru 2.7.0 | [zlib-style](libctru.txt) · [Source](https://github.com/devkitPro/libctru/tree/v2.7.0) |
| citro2d 1.7.0 | [zlib](citro2d.license.txt) · [Source](https://github.com/devkitPro/citro2d) |
| citro3d 1.7.1 | [zlib](citro3d.license.txt) · [Source](https://github.com/devkitPro/citro3d) |
| libjpeg-turbo 3.1.3 | [IJG](README.ijg), [BSD and license notes](libjpeg-turbo.md) · [Source](https://github.com/libjpeg-turbo/libjpeg-turbo/tree/3.1.3) |
| Mbed TLS 3.6.8 | [GPL-2.0-or-later option, version 2](mbedtls.txt) · [Source](https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-3.6.8). The handheld builds this library with Dualink's own client configuration. |
| GCC 16.1 runtime | [Runtime Library Exception](https://www.gnu.org/licenses/gcc-exception-3.1.html) |
| newlib | [License notices](newlib.txt) |
| bannertool 1.2.3 | [MIT](bannertool.txt). Build tool for a silent, original banner. |
| CIA launch screen | [yellows8, ctr-logobuilder](https://github.com/yellows8/ctr-logobuilder/tree/3f69b644d8c26d69da0de8e479140c12fdbd5f2b). The author provides the prebuilt homebrew logo for use with makerom. Used unmodified. |

The system font and DSP component stay on the user's device. The standard and Direct packages include no firmware, game, console keys or external streaming runtime. An optional personal package with a supplied installer is outside those distributions.
