#include "../include/kernel.h"

extern timer Timer;

void
KernelInitialization(vector *VGACursor)
{
	/*** 初始化 ***/
	VGAPrintf(VGACursor, "\nKernel initialization:\n");
	VGAPrintf(VGACursor, "---------------");
	VGAPrintf(VGACursor, "---------------");
	VGAPrintf(VGACursor, "---------------\n");

	// 串口
	InitSerialPort();
	VGAPrintf(VGACursor, "Serial port initialization complete\n");

	// IDT
	InitIdt();
	VGAPrintf(VGACursor, "IDT initialization complete\n");

	// PIC
	InitPic(0x20, 0x28); // IDT的第32项
	VGAPrintf(VGACursor, "PIC initialization complete\n");

	// PIT
	InitPit();
	VGAPrintf(VGACursor, "PIT initialization complete\n");

	asm volatile("sti");
}

void
kernel_main()
{
	CloseBIOSCursor();
	vector VGACursor = {0, 0};
	VGAClearScreen(&VGACursor);

	VGAPrintf(&VGACursor, "Hello, %s!\n", "KunalOS");
	KernelInitialization(&VGACursor);

	for(;;)
	{
		asm("hlt");
	}
}
