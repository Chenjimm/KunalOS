#include "../include/kernel.h"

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
	uint32 PageStatus = BYTE_GET_BIT(Bitmap[BitmapEntry], BitmapBit);
	if(PageStatus == 0)
	{
		// Bitmap[BitmapEntry] |= 1u << BitmapBit;
		BYTE_SET_BIT(Bitmap[BitmapEntry], BitmapBit);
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
	uint32 PageStatus = BYTE_GET_BIT(Bitmap[BitmapEntry], BitmapBit);
	if(PageStatus == 1)
	{
		BYTE_CLEAN_BIT(Bitmap[BitmapEntry], BitmapBit);
		return 0;
	}
	else
	{
		return 1;
	}
}
