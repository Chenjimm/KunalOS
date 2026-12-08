#include "../include/kernel.h"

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
	volatile uint32 * E820EndAddress = (volatile uint32 *)E820End_ADDRESS_POINTER;
	uint32 EntryCount = (*E820EndAddress - E820ADDRESS) / 24;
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

