#include "../include/kernel.h"

void
IrqHandle(regs* Regs)
{
	uint8 Vector = (uint8)Regs->Vector;

	switch(Vector)
	{
		case 0x20:
		{
			PitHandle();
		} break;

		case 0x21:
		{
			KeyboardHandle();
		} break;
	}
	SendPicEqi(Vector - 32);
}
