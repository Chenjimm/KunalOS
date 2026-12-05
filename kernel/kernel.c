#include "../include/kernel.h"

extern timer Timer;
extern keyboard_info KeyboardInfo;

extern const char keymap_shift[128];
extern const char keymap_normal[128];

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

	// init buffer
	uint8 TimeoutBuffer[8] = {};
	fifo TimeoutFifo = {};
	FifoInitialization(&TimeoutFifo, TimeoutBuffer, 8);

	uint8 KeyCodeBuffer[256] = {};
	FifoInitialization(&KeyboardInfo.KeyCodeFifo, KeyCodeBuffer, 256);

	for(;;)
	{
		asm volatile("cli");
		if(TimeoutFifo.ItemCount == 0 && KeyboardInfo.KeyCodeFifo.ItemCount == 0)
		{
			asm volatile("sti");
			asm volatile("hlt");
		}
		else
		{
			if(TimeoutFifo.ItemCount > 0)
			{
				uint8 Item;
				FifoGetItem(&TimeoutFifo, &Item);
				VGAPrintf(&VGACursor, "Timer %d has expired\n", Item);
			}
			if(KeyboardInfo.KeyCodeFifo.ItemCount > 0)
			{
				uint8 Item;
				FifoGetItem(&KeyboardInfo.KeyCodeFifo, &Item);
				KeyboardFlagHandle(Item, &VGACursor);
			}
		}
	}
}
