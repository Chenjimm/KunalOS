#include "../include/kernel.h"

keyboard_info KeyboardInfo;

void
KeyboardHandle(void)
{
	uint8 KeyCode = inb(0x60);
	FifoPutItem(&KeyboardInfo.KeyCodeFifo, KeyCode);

	return;
}
