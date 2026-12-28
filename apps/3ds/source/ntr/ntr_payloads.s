@ SPDX-License-Identifier: GPL-2.0-only
@ Unmodified NTR-HR v0.3.9.0 payloads from the regular BootNTR Selector release.
@ Provenance, hashes and source are recorded in source/ntr/README.md.
.section .rodata

.macro payload name, file
.balign 4
.global ntr_payload_\name\()_begin
.global ntr_payload_\name\()_end
ntr_payload_\name\()_begin:
    .incbin "assets/ntr/\file"
ntr_payload_\name\()_end:
.endm

payload boot, "ntr.hr.boot.bin"
payload menu, "ntr.hr.menu.bin"
payload pm, "ntr.hr.pm.bin"
payload nwm, "ntr.hr.nwm.bin"
payload game, "ntr.hr.game.bin"
payload nwm_o3ds, "ntr.hr.nwm.o3ds.bin"
payload csnd, "ntr.hr.csnd.bin"
