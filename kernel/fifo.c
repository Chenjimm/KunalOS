#include "../include/kernel.h"

void 
FifoInitialization(fifo *Fifo, uint8 *Buffer, uint32 Size)
{
	Fifo->Size = Size;
	Fifo->ItemCount = 0;
	Fifo->WritePointer = 0;
	Fifo->ReadPointer = 0;
	Fifo->Buffer = Buffer;
}

int
FifoPutItem(fifo *Fifo, uint8 Item)
{
	if(Fifo->ItemCount == Fifo->Size) return(-1);
	Fifo->Buffer[Fifo->WritePointer] = Item;

	Fifo->WritePointer++;
	Fifo->ItemCount++;
	if(Fifo->WritePointer == Fifo->Size) Fifo->WritePointer = 0;

	return(0);
}

int
FifoGetItem(fifo *Fifo, uint8 *Item)
{
	if(Fifo->ItemCount == 0) return(-1);
	*Item = Fifo->Buffer[Fifo->ReadPointer];

	Fifo->ReadPointer++;
	Fifo->ItemCount--;
	if(Fifo->ReadPointer == Fifo->Size) Fifo->ReadPointer = 0;

	return(0);
}
