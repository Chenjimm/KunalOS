#include "../include/kernel.h"

void
kernel_main()
{
	CloseBIOSCursor();
	InitSerialPort();
	InitIdt();

	vector VGACursor = {0, 0};
	VGAClearScreen(&VGACursor);

	VGAPrintf(&VGACursor, "Hello, %s!\n", "KunalOS");
	SerialPutChar('S');

	for(;;)
	{
		asm("hlt");
	}
}
