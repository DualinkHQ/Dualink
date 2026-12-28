# Bundled NTR-HR 3.6 HR loader

This directory lets Dualink load the NTR-HR 3.6 HR runtime without BootNTR Selector. It is used only by the standard build.

## Sources

- Loader: adapted from [xzn/BootNTR](https://github.com/xzn/BootNTR/tree/c38e48fe6a252f6071b87c0605be6c5a6fa89df1) branch `ntr_bins` (MIT). `ntr_launcher.c`, `memory_functions.c`, `firmware.c`, `homemenu.c` and `kernel.c` correspond to the upstream files of the same names. UI screens, debug dumps, old 3DS warning screens and the filesystem config reader were removed; `glue.c` supplies the fixed paths and globals. `csvc.h`, `csvc.s` and `misc.s` are unchanged (the zlib-style notice is retained in `csvc.h`/`csvc.s`).
- Payloads: the seven unmodified `ntr.hr.*.bin` files from the RomFS of the regular [BootNTR Selector v0.3.9.0](https://github.com/xzn/ntr-hr/releases/tag/v0.3.9.0) package (`BootNTRSelector-PabloMK7-Banner.cia`, SHA-256 `eed19b0e5c9a47a0f17863bee70d3322b8ac536b98c566762880951e668be82d`). These are NTR-HR, built from [xzn/ntr-hr](https://github.com/xzn/ntr-hr) and licensed GPL-2.0. The files are stored in `assets/ntr/` and embedded into the standard executable by `ntr_payloads.s`. The Mode3 `ntr.hr.nwm.mem3.bin` payload is not bundled because Dualink always loads 3.6 HR in regular mode (`memMode` 0).

| Payload | Bytes | SHA-256 |
| --- | ---: | --- |
| `ntr.hr.boot.bin` | 13,984 | `ef9b988913977da3add4212c8d1fdfc63731e9c25893a534b7ce0c279022cd99` |
| `ntr.hr.menu.bin` | 120,224 | `9d6c36d343b15a3b00355a76848cb98d9c5e2d69cc38115259673b694cfa6f05` |
| `ntr.hr.pm.bin` | 54,704 | `9643f9058a6fb6bf43462de78cc3800304bcdc8604bd118aa065fe18f544edf2` |
| `ntr.hr.nwm.bin` | 259,846 | `93b33b7bdc68588ed354a7534e3a4b04a435aa10bfcb663b0ae73f1803699b6d` |
| `ntr.hr.game.bin` | 52,208 | `44739dcbde86ad628938b5f4e89b0614c8f094b7171264f20d46bd9fa874216c` |
| `ntr.hr.nwm.o3ds.bin` | 111,208 | `7708854cd11622e823114d61e5747db4dbb0f9fcfe56c4a71916808d8518a5bc` |
| `ntr.hr.csnd.bin` | 15,808 | `b7aaa93ce99c7771a2e86ce92f164e051b224f16667924e998930c9453f7799c` |

Licenses: [BootNTR (MIT)](../../third_party/bootntr.txt), [NTR-HR (GPL-2.0)](../../third_party/ntr-hr.txt). The whole handheld is GPL-2.0-only; see [LICENSING.md](../../LICENSING.md).

## Runtime

`ntr_launch.cpp` creates `sdmc:/3ds/Dualink/ntr/` and `sdmc:/3ds/Dualink/ntr/plugin/`, relocates the same embedded paths as BootNTR's `pathPatcher.c` (`ntr/payload_patch.cpp`) and writes the seven patched files there. It then calls the ported `bnBootNTR()`. The NTR-HR runtime reads its components and `ntr_settings.ini` from `sdmc:/3ds/Dualink/ntr/`.

The loader requires Luma3DS v13 or newer with the 3GX loader (`plg:ldr`), the same environment as BootNTR Selector v0.3.9.0, and the extra system calls declared in `assets/app.rsf` (`OpenProcess`, `OpenThread`, `InvalidateProcessDataCache`, `FlushProcessDataCache`, `StartInterProcessDma`, `GetThreadList`, `ControlProcessMemory`, `MapProcessMemory`, `UnmapProcessMemory`, `Backdoor`, `QueryProcessMemory`) plus `ptm:sysm` for the restart prompt. The Direct build links neither these objects nor the payloads. The loader has not been tested on hardware; the payload relocation and output files are checked by `tools/host/ntr-payload-test.cpp` (run from `apps/3ds` by `tools/host-test.sh`).
