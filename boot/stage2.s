[bits 16]

global stage2_start
section .stage2 exec

stage2_start:
	mov bx, load_success_string
	call print_start

; enable a20 address line
	call enable_a20
	cmp ax, 1
	je a20_fail
	mov bx, a20_success

; clear screen
	; mov ax, 0x0600
	; mov bx, 0x0700
	; mov cx, 0
	; mov dx, 0x184f
	; int 0x10

	call print_start

; load GDT(falt model) and enter 32-bit mode
	call SwitchToProtectedMode

[bits 32]
extern kernel_main

BeginProtectedMode:
	call kernel_main
	hlt


a20_fail:
	mov bx, a20_fail_string
	call print_start
	jmp $

load_success_string:
	db "Loaded successfully", 0x0d, 0x0a, 0

a20_success:
	db "a20 enable", 0x0d, 0x0a, 0

a20_fail_string:
	db "a20 fail", 0x0d, 0x0a, 0

%include "../include/asm/print.s"
%include "../include/asm/a20.s"
%include "../include/asm/gdt.s"
%include "../include/asm/protectde_mode.s"
