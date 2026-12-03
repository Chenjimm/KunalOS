#include "../include/kernel.h"

typedef struct {
	uint32 count;
} timer;

timer Timer;

#define PIT_CTRL 0x43
#define PIT_CNT0 0x40
void
InitPit()
{
	outb(PIT_CTRL, 0x34);
	outb(PIT_CNT0, 0x9c);
	outb(PIT_CNT0, 0x2e);
	Timer.count = 0;
}

void
PitHandle()
{
	SerialPutChar('S');
	Timer.count++;
}

typedef struct {
	uint32 gs, fs, es, ds;
	uint32 edi, esi, ebp, esp, ebx, edx, ecx, eax;
	uint32 Vector, ErrorCode;
	uint32 eip, cs, eflags;
} regs;

void
IrqHandle(regs* Regs)
{
	uint8 Vector = (uint8)Regs->Vector;

	switch(Vector)
	{
		case 0x20:
		{
			PitHandle();
		} break;
	}
	SendPicEqi(Vector);
}

void
kernel_main()
{
	CloseBIOSCursor();
	vector VGACursor = {0, 0};
	VGAClearScreen(&VGACursor);

	VGAPrintf(&VGACursor, "Hello, %s!\n", "KunalOS");

	/*** 初始化 ***/
	VGAPrintf(&VGACursor, "\nKernel initialization:\n");
	VGAPrintf(&VGACursor, "---------------");
	VGAPrintf(&VGACursor, "---------------");
	VGAPrintf(&VGACursor, "---------------\n");

	// 串口
	InitSerialPort();
	VGAPrintf(&VGACursor, "Serial port initialization complete\n");

	// IDT
	InitIdt();
	VGAPrintf(&VGACursor, "IDT initialization complete\n");

	// PIC
	InitPic(0x20, 0x28); // IDT的第32项
	VGAPrintf(&VGACursor, "PIC initialization complete\n");

	// PIT
	InitPit();
	VGAPrintf(&VGACursor, "PIT initialization complete\n");

	asm("sti");

	for(;;)
	{
		VGAPrintf(&VGACursor, "%d\n", Timer.count);
		asm("hlt");
	}
}
