#include "../include/kernel.h"

extern timer Timer;
extern keyboard_info KeyboardInfo;

extern const char keymap_shift[128];
extern const char keymap_normal[128];

#define E820Address 0x500

typedef struct e820entry {
	uint32 Base2;
	uint32 Base1;
	uint32 Length2;
	uint32 Length1;
	uint32 Type;
	uint32 ACPI;
} e820entry;

uint32
CountBitSize(uint32 Length)
{
	uint32 TotalPage = Length / 4096;
	uint32 TotalByte = TotalPage / 8;
	return TotalByte;
}

uint32
E820EntryDecode(vector *VGACursor, uint32 *Base, uint32 *Length)
{
	volatile uint32 * E820EndAddress = (volatile uint32 *)0x4FC;
	uint32 EntryCount = (*E820EndAddress - E820Address) / 24;
	for(uint32 i = 0; i < EntryCount; i++)
	{
		volatile e820entry *E820Entry = (volatile e820entry *)0x500 + i;
		if((i > 0 && E820Entry->Type == 1) && (!E820Entry->Base1))
		{
			VGAPrintf(VGACursor, "Allocate Base %U, Length %U, Type %d\n", E820Entry->Base2, E820Entry->Length2 ,E820Entry->Type);
			*Base = E820Entry->Base1;
			*Length = E820Entry->Length1;
			return CountBitSize(E820Entry->Length2);
		}
	}
	return -1;
}

uint32
MemorySetZero(void *ArrayAddress, uint32 Count)
{
	uint8 *Pointer = (uint8*)ArrayAddress;
	for(uint32 i = 0; i < Count; i++)
	{
		Pointer[i] = 0;
	}
	return 1;
}

uint32
AllocPage(uint32 Page, uint8 *Bitmap, uint32 BitmapSize)
{
	uint32 BitmapEntry = Page / 8;
	if(BitmapEntry >= BitmapSize) return 1;
	uint32 BitmapBit = Page % 8;
	uint32 PageStatus = (Bitmap[BitmapEntry] >> BitmapBit) & 1u;
	if(PageStatus == 0)
	{
		Bitmap[BitmapEntry] |= 1u << BitmapBit;
		return 0;
	}
	else
	{
		return 1;
	}
}

uint32
FreePage(uint32 Page, uint8 *Bitmap, uint32 BitmapSize)
{
	uint32 BitmapEntry = Page / 8;
	if(BitmapEntry >= BitmapSize) return 1;
	uint32 BitmapBit = Page % 8;
	uint32 PageStatus = (Bitmap[BitmapEntry] >> BitmapBit) & 1u;
	if(PageStatus == 1)
	{
		Bitmap[BitmapEntry] &= ~(1u << BitmapBit);
		return 0;
	}
	else
	{
		return 1;
	}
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
