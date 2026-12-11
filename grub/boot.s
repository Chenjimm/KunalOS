[bits 32]
section .multiboot
align 4
	dd 0x1BADB002 ; magic number
	dd 0x00000003 ; flags
	dd 0xE4524FFB ; checksum

section .text
global _start
_start:
	cli ; 取消中断
	cld	; 清理df, 这样esi或edi就是递增的
	mov esp, stack_top ; mulitboot 接管后需要建立栈

	mov esi, message ; 将esi指向字符串开头
	mov edi, 0xB8000  ; VGA显存地址

.next:
	lodsb			 ; 读一个字符到al, esi++
	test al, al		 ; 当al为0, 停止打印
	jz .hang		 ; 跳转到等待
	mov ah, 0x0f	 ; ah = 黑底白字
	stosw			 ; 将ax写到[edi]
	jmp .next		 ; 循环

.hang:
	hlt ; 等待
	jmp .hang

section .rodata
message:
	db "MB OK", 0 ; 信息字符串

section .bss
align 16
stack_bottom:
	resb 16384 ; create 16KB stack
stack_top:
