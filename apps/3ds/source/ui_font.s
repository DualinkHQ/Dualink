@ SPDX-License-Identifier: GPL-2.0-only
@ UI font subset, see third_party/noto-OFL.txt.
.section .rodata
.balign 4
.global ui_font_data
.global ui_font_size
ui_font_data:
    .incbin "assets/ui.bcfnt"
ui_font_end:
.balign 4
ui_font_size:
    .word ui_font_end - ui_font_data
.balign 4
.global update_roots
update_roots:
    .incbin "assets/github-roots.pem"
    .byte 0
