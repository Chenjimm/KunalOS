#include "../include/kernel.h"

void
outb(uint16 port, uint8 val)
{
    __asm__ volatile ( "outb %b0, %w1" : : "a"(val), "Nd"(port) : "memory");
    /* There's an outb %al, $imm8 encoding, for compile-time constant port numbers that fit in 8b. (N constraint).
     * Wider immediate constants would be truncated at assemble-time (e.g. "i" constraint).
     * The  outb  %al, %dx  encoding is the only option for all other cases.
     * %1 expands to %dx because  port  is a uint16_t.  %w1 could be used if we had the port number a wider C type */
}

uint8
inb(uint16 port)
{
    uint8 ret;
    __asm__ volatile ( "inb %w1, %b0"
                   : "=a"(ret)
                   : "Nd"(port)
                   : "memory");
    return ret;
}

void
io_wait(void)
{
    outb(0x80, 0);
}

uint32
save_flag()
{
	uint32 Flags;
    __asm__ __volatile__(
        "pushfl\n\t"
        "popl %0\n\t"
        "cli"
        : "=r"(Flags)
        :
        : "memory", "cc"
    );
    return Flags;
}

void
restore_flag(uint32 Flags)
{
	__asm__ __volatile__(
        "pushl %0\n\t"
        "popfl"
        :
        : "r"(Flags)
        : "memory", "cc"
    );
}
