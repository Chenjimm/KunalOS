#include "../include/kernel.h"

extern timer Timer;
extern keyboard_info KeyboardInfo;

extern const char keymap_shift[128];
extern const char keymap_normal[128];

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
	
	uint32 MemoryBase, MemoryLength;
	uint32 BitmapSize = E820EntryDecode(&VGACursor, &MemoryBase, &MemoryLength);
	uint8 Bitmap[BitmapSize];
	VGAPrintf(&VGACursor, "BitmapSize %d\n", BitmapSize);
	MemorySetZero(Bitmap, BitmapSize);
	VGAPrintf(&VGACursor, "AllocPage 1      : %U\n", AllocPage(1, Bitmap, BitmapSize));
	VGAPrintf(&VGACursor, "AllocPage 1 Again: %U\n", AllocPage(1, Bitmap, BitmapSize));
	VGAPrintf(&VGACursor, "AllocPage 982681 : %U\n", AllocPage(982681, Bitmap, BitmapSize));
	VGAPrintf(&VGACursor, "FreePage 1       : %U\n", FreePage(1, Bitmap, BitmapSize));
	VGAPrintf(&VGACursor, "FreePage 2       : %U\n", FreePage(2, Bitmap, BitmapSize));
	VGAPrintf(&VGACursor, "FreePage 999999 : %U\n", FreePage(999999, Bitmap, BitmapSize));
	VGAPrintf(&VGACursor, "AllocPage 1      : %U\n", AllocPage(1, Bitmap, BitmapSize));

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
