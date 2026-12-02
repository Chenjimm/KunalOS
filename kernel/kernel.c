#include "../include/kernel.h"

__attribute__((aligned(0x10))) 
static idt_entry Idt[IDT_MAX_DESCRIPTORS];

static idtr IdtR;

extern void* IsrStubTable[];

void
ExceptionHandler()
{
    __asm__ volatile ("cli; hlt");
	while(1) __asm__ volatile ("hlt");
}

void
SetIdtDescriptor(uint8 IdtIndex, void *Isr, uint8 Flags)
{
	idt_entry *Descriptor = &Idt[IdtIndex];

	Descriptor->IsrLow = (uint32)Isr & 0xFFFF;
	Descriptor->KernelCs = 0x08;
	Descriptor->Reserved = 0;
	Descriptor->Attributes = Flags;
	Descriptor->IsrHigh = (uint32)Isr >> 16;
}


void
InitIdt(void)
{
	// idtr
	IdtR.Base = (uint32)&Idt[0];
	IdtR.Limit = (uint16)sizeof(idt_entry)*IDT_MAX_DESCRIPTORS - 1;

	for(int Entry = 0; Entry < 32; Entry++)
	{
		SetIdtDescriptor(Entry, IsrStubTable[Entry], 0x8e);
	}

	__asm__ volatile ("lidt %0" : : "m"(IdtR)); // load the new IDT
    __asm__ volatile ("sti"); // set the interrupt flag
}

void
kernel_main()
{
	CloseBIOSCursor();
	InitSerialPort();
	InitIdt();

	vector VGACursor = {0, 0};
	VGAClearScreen(&VGACursor);

	VGAPrintf(&VGACursor, "Hello, %s!\n", "KunalOS");
	SerialPutChar('S');

	for(;;)
	{
		asm("hlt");
	}
}
