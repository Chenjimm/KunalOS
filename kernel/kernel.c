#include "../include/kernel.h"

extern timer Timer;
extern keyboard_info KeyboardInfo;

extern const char keymap_shift[128];
extern const char keymap_normal[128];

typedef struct e820entry {
	uint64 Base;
	uint64 Length;
	uint32 Type;
	uint32 ACPI;
} e820entry;

void
DecodeE820Entry(vector *VGACursor)
{
	
	volatile uint32 * E820EndAddress = (volatile uint32 *)0x4FC;
	uint32 EntryCount = (*E820EndAddress - 0x500) / 24;
	for(int i = 0; i < EntryCount; i++)
	{
		volatile e820entry *E820Entry = (volatile e820entry *)0x500 + i;
		VGAPrintf(VGACursor, "%d: Type = %d\n", i, E820Entry->Type);
	}

	return;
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
	
	DecodeE820Entry(&VGACursor);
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
