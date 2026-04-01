; FURKAN OS - boot.asm
; Multiboot + VESA 800x600x32 grafik modu (Gelistirici: Ahmet Furkan Ozdemir)

MBOOT_MAGIC   equ 0x1BADB002
MBOOT_FLAGS   equ (1<<0)|(1<<1)|(1<<2)   ; bellek + mod bilgisi + video
MBOOT_CHKSUM  equ -(MBOOT_MAGIC + MBOOT_FLAGS)

; Video istekleri
MBOOT_VIDEO_MODE   equ 0        ; grafik modu
MBOOT_VIDEO_WIDTH  equ 800
MBOOT_VIDEO_HEIGHT equ 600
MBOOT_VIDEO_DEPTH  equ 32

section .multiboot
align 4
    dd MBOOT_MAGIC
    dd MBOOT_FLAGS
    dd MBOOT_CHKSUM
    dd 0,0,0,0,0
    dd MBOOT_VIDEO_MODE
    dd MBOOT_VIDEO_WIDTH
    dd MBOOT_VIDEO_HEIGHT
    dd MBOOT_VIDEO_DEPTH

section .bss
align 16
stack_bottom:
    resb 16384   ; 16KB stack
stack_top:

section .text
global _start
extern kernel_main

_start:
    mov  esp, stack_top
    push ebx        ; multiboot info pointer
    push eax        ; multiboot magic
    call kernel_main
.hang:
    cli
    hlt
    jmp .hang