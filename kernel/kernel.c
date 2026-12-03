#include "../include/kernel.h"

void
kernel_main()
{
	CloseBIOSCursor();
	InitSerialPort();
	InitIdt();
	InitPic(0x20, 0x28); // IDT的第32项

	vector VGACursor = {0, 0};
	VGAClearScreen(&VGACursor);

	VGAPrintf(&VGACursor, "Hello, %s!\n", "KunalOS");

	for(;;)
	{
		asm("hlt");
	}
}
