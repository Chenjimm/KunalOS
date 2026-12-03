#include <stdarg.h>

// type
typedef char  int8;
typedef short int16;
typedef int   int32;

typedef unsigned char  uint8;
typedef unsigned short uint16;
typedef unsigned int   uint32;


// asmfunc
void
outb(uint16 port, uint8 val);

uint8
inb(uint16 port);

void
io_wait(void);

// VAG
#define VGA_BLACK         0x0
#define VGA_BLUE          0x1
#define VGA_GREEN         0x2
#define VGA_CYAN          0x3
#define VGA_RED           0x4
#define VGA_MAGENTA       0x5
#define VGA_BROWN         0x6
#define VGA_LIGHT_GRAY    0x7
#define VGA_DARK_GRAY     0x8
#define VGA_LIGHT_BLUE    0x9
#define VGA_LIGHT_GREEN   0xa
#define VGA_LIGHT_CYAN    0xb
#define VGA_LIGHT_RED     0xc
#define VGA_LIGHT_MAGENTA 0xd
#define VGA_YELLOW        0xe
#define VGA_WHITE         0xf

typedef struct vector {
	int X;
	int Y;
} vector;

void
CloseBIOSCursor();

void
VGAWriteChar(unsigned char CharCode, uint8 CharColor, uint8 BackgroundColor, vector Vector);

void
VGAClearScreen(vector* VGACursor);

void
VGAScroll(vector *VGACursor);

void
VGAChangeLine(vector *VGACursor);

void
VGAPutChar(vector *VGACursor, unsigned char CharCode);

void
VGAPutString(vector *VGACursor, char* String);

void
VGAPrintf(vector *VGACursor, char* String, ...);

// Serial Port
#define PORT 0x3f8 // COM1 base address

int
InitSerialPort();

int
serial_received();

char
SerialRead();

int
is_transmit_empty();

void
SerialPutChar(char a);

// IDT
// 创建IDT的目的是为了调用中断处理程序(ISR)
// 中断发生时，CPU会根据中断读区IDT的条目(Entry)，调用ISR

#define IDT_MAX_DESCRIPTORS 256

// 一个IDT条目的结构
typedef struct
{
	uint16 IsrLow;
	uint16 KernelCs;
	uint8 Reserved;
	uint8 Attributes;
	uint16 IsrHigh;
} __attribute__((packed)) idt_entry;

// IDTR指向的结构
typedef struct
{
	uint16 Limit;
	uint32 Base;
} __attribute__((packed)) idtr;

__attribute__((noreturn)) void
ExceptionHandler(void);

void
SetIdtDescriptor(uint8 IdtIndex, void *Isr, uint8 Flags);

void
InitIdt(void);
