#include "../include/kernel.h"

timer Timer;

void
InitPit()
{
	outb(PIT_CTRL, 0x34);
	outb(PIT_CNT0, 0x9c);
	outb(PIT_CNT0, 0x2e);
	Timer.Count = 0;
	Timer.Timeout = 0;
	return;
}

void
PitHandle()
{
	Timer.Count++;
	if(Timer.Timeout > 0)
	{
		Timer.Timeout--;
		if(Timer.Timeout == 0) FifoPutItem(Timer.Fifo, Timer.DoneData);
	}
	return;
}

void
SetTimer(uint32 Timeout, fifo *Fifo, uint8 DoneData)
{
	uint32 Flags = save_flag();
	Timer.Timeout = Timeout;
	Timer.Fifo = Fifo;
	Timer.DoneData = DoneData;
	restore_flag(Flags);
}
