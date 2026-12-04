#include "../include/kernel.h"

void
SendPicEqi(uint8 Irq)
{
	if(Irq >= 8) outb(PIC2_COMMAND, EQI);
	outb(PIC1_COMMAND, EQI);
}

void
InitPic(int Offset1, int Offset2)
{
	// Init PIC
	outb(PIC1_COMMAND, ICW1_INIT|ICW1_ICW4);
	io_wait();
	outb(PIC2_COMMAND, ICW1_INIT|ICW1_ICW4);
	io_wait();

	// Offset
	outb(PIC1_DATA, Offset1);
	io_wait();
	outb(PIC2_DATA, Offset2);
	io_wait();

	// IRQ->PIC2
	outb(PIC1_DATA, 1 << CASCADE_IRQ);
	io_wait();
	outb(PIC2_DATA, CASCADE_IRQ);
	io_wait();

	outb(PIC1_DATA, ICW4_8086);
	io_wait();
	outb(PIC2_DATA, ICW4_8086);
	io_wait();

	// 取消屏蔽中断
	outb(PIC1_DATA, 0xff);
	outb(PIC2_DATA, 0xff);

	CleanIrqMask(0);
	CleanIrqMask(1);
}

void
SetIrqMask(int IrqLine)
{
	uint16 Port;
	uint8 Value;
	if(IrqLine < 8)
	{
		Port = PIC1_DATA;
	}
	else
	{
		Port = PIC2;
		IrqLine -= 8;
	}
	Value = inb(Port) | 1 << IrqLine;
	outb(Port, Value);
}

void
CleanIrqMask(int IrqLine)
{
	uint16 Port;
	uint8 Value;
	if(IrqLine < 8)
	{
		Port = PIC1_DATA;
	}
	else
	{
		Port = PIC2;
		IrqLine -= 8;
	}
	Value = inb(Port) & ~(1 << IrqLine);
	outb(Port, Value);
}


