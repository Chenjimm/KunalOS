; ---extern---

extern IrqHandle
extern ExceptionHandler

; ---func define---

global EnablePaging
EnablePaging:
  	push ebp
  	mov ebp, esp
	pusha

  	; 让cr3指向页目录
  	mov eax, [ebp+8]
  	mov cr3, eax

  	; 将cr4第4位设置为1
  	mov eax, cr4
  	or eax, 0x00000010
  	mov cr4, eax
 
  	; 将cr0的最高位设置为1
  	mov eax, cr0
  	or eax, 0x80000000
  	mov cr0, eax

  	popa
  	pop ebp
  	ret

; 用宏定义前32(0x20)个中断项
%macro IsrErrStub 1
IsrStub%+%1:
    call ExceptionHandler
    iret 
%endmacro
; if writing for 64-bit, use iretq instead
%macro IsrNoErrStub 1
IsrStub%+%1:
    call ExceptionHandler
    iret
%endmacro

%macro ISR_NOERR 1
global isr%+%1
isr%+%1:
	push dword 0 ; Fake error code
	push dword %1
	jmp IrqRoutine
%endmacro

%macro ISR_ERR 1
global isr%+%1
isr%+%1:
	push dword %1
	call IrqRoutine
%endmacro

IrqRoutine:
	pusha
	push ds
	push es
	push fs
	push gs

	mov ax, 0x10
	mov ds, ax
	mov es, ax
	mov	fs, ax
	mov gs, ax

	push esp
	call IrqHandle
	add esp, 4

	pop gs
	pop fs
	pop es
	pop ds
	popa
	add esp, 8

	iret

IsrNoErrStub 0
IsrNoErrStub 1
IsrNoErrStub 2
IsrNoErrStub 3
IsrNoErrStub 4
IsrNoErrStub 5
IsrNoErrStub 6
IsrNoErrStub 7
IsrErrStub    8
IsrNoErrStub 9
IsrErrStub    10
IsrErrStub    11
IsrErrStub    12
IsrErrStub    13
IsrErrStub    14
IsrNoErrStub 15
IsrNoErrStub 16
IsrErrStub    17
IsrNoErrStub 18
IsrNoErrStub 19
IsrNoErrStub 20
IsrNoErrStub 21
IsrNoErrStub 22
IsrNoErrStub 23
IsrNoErrStub 24
IsrNoErrStub 25
IsrNoErrStub 26
IsrNoErrStub 27
IsrNoErrStub 28
IsrNoErrStub 29
IsrErrStub    30
IsrNoErrStub 31

ISR_NOERR 32
ISR_NOERR 33

global IsrStubTable
IsrStubTable:
%assign i 0 
%rep    32 
    dd IsrStub%+i ; use DQ instead if targeting 64-bit
%assign i i+1 
%endrep
	dd isr32
	dd isr33
