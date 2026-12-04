#include "../include/kernel.h"

timer Timer;

void
InitPit()
{
	outb(PIT_CTRL, 0x34);
	outb(PIT_CNT0, 0x9c);
	outb(PIT_CNT0, 0x2e);
	Timer.count = 0;
}

void
PitHandle()
{
	Timer.count++;
}
