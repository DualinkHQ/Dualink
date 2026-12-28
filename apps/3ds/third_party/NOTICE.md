# Dualink handheld components

This software is based in part on the work of the Independent JPEG Group.

| Component | Terms and source |
| --- | --- |
| UI font | [SIL Open Font License 1.1](noto-OFL.txt) · [Noto Sans CJK JP Regular](https://github.com/notofonts/noto-cjk/tree/main/Sans/OTF/Japanese), subset and converted to BCFNT for Dualink. Copyright 2014-2021 Adobe (http://www.adobe.com/). Noto is a trademark of Google Inc. |
| GitHub HTTPS roots | Public CA certificates from Ubuntu's [Mozilla trust store](https://wiki.mozilla.org/CA). ISRG Root X1/X2, Sectigo R46/E46, USERTrust RSA/ECC, DigiCert Global Root G2/G3 and DigiCert TLS G5 RSA/ECC. |
| libctru 2.7.0 | [zlib-style](libctru.txt) · [Source](https://github.com/devkitPro/libctru/tree/v2.7.0) |
| citro2d 1.7.0 | [zlib](citro2d.license.txt) · [Source](https://github.com/devkitPro/citro2d) |
| citro3d 1.7.1 | [zlib](citro3d.license.txt) · [Source](https://github.com/devkitPro/citro3d) |
| libjpeg-turbo 3.1.3 | [IJG](README.ijg), [BSD and license notes](libjpeg-turbo.md) · [Source](https://github.com/libjpeg-turbo/libjpeg-turbo/tree/3.1.3) |
| Mbed TLS 3.6.8 | [GPL-2.0-or-later option, version 2](mbedtls.txt) · [Source](https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-3.6.8). The handheld builds this library with Dualink's own client configuration. |
| GCC 16.1 runtime | [Runtime Library Exception](https://www.gnu.org/licenses/gcc-exception-3.1.html) |
| newlib | [License notices](newlib.txt) |
| bannertool 1.2.3 | [MIT](bannertool.txt). Build tool for a silent, original banner. |
| CIA launch screen | [yellows8, ctr-logobuilder](https://github.com/yellows8/ctr-logobuilder/tree/3f69b644d8c26d69da0de8e479140c12fdbd5f2b). The author provides the prebuilt homebrew logo for use with makerom. Used unmodified. |
| BootNTR loader (`ntr_bins`, commit `c38e48fe`) | [MIT](bootntr.txt); `csvc.h` and `csvc.s` retain their zlib-style notice · [Source](https://github.com/xzn/BootNTR/tree/c38e48fe6a252f6071b87c0605be6c5a6fa89df1) |
| NTR-HR 3.6 HR payloads (BootNTR Selector v0.3.9.0) | [GPL-2.0](ntr-hr.txt) · [Source](https://github.com/xzn/ntr-hr) and [release](https://github.com/xzn/ntr-hr/releases/tag/v0.3.9.0). Provenance and hashes are in [source/ntr/README.md](../source/ntr/README.md). |

The system font and DSP component stay on the user's device. Neither package includes firmware, games, console keys or the BootNTR Selector installer. The standard package embeds the NTR-HR 3.6 HR payloads and the BootNTR loader listed above; the Direct package omits them.
