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

uint32
save_flag();

void
restore_flag(uint32 Flags);

// FIFO
typedef struct fifo {
	uint8 *Buffer;
	uint32 Size, WritePointer, ReadPointer, ItemCount;
} fifo;

void 
FifoInitialization(fifo *Fifo, uint8 *Buffer, uint32 Size);

int
FifoPutItem(fifo *Fifo, uint8 Item);

int
FifoGetItem(fifo *Fifo, uint8 *Item);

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

#define TAB 2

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

void
SerialPutString(char* String);

void
SerialPrintf(char* String, ...);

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

// PIC

// PIC负责通知CPU中断事件的发生，否则CPU不得不轮询系统中的所有设备。
// 每个芯片（主芯片和从芯片）都有一个命令端口和一个数据端口（见下表）。当没有发出命令时，数据端口允许我们访问 8259 PIC 的中断掩码寄存器（IMR）。
// 芯片 - 用途   | I/O 端口
// --------------+--------
// 主 PIC - 命令 | 0x0020
// 主 PIC - 数据 | 0x0021
// 从 PIC - 命令 | 0x00A0
// 从 PIC - 数据 | 0x00A1
#define PIC1			0x0020
#define PIC2			0x00A0
#define PIC1_COMMAND	PIC1
#define PIC2_COMMAND	PIC2
#define PIC1_DATA		(PIC1 + 1)
#define PIC2_DATA		(PIC2 + 1)

// 每个PIC有八个接口来接收中断请求(IRQ)，主PIC有7个，另外一个(IRQ2)来连接从PIC
// 发送中断结束命令：向PIC发送EOI(0x20)，向主PIC发送COMMAND发送EQI。如果是向从PIC发送，也要向主PIC发送

#define EQI 0x20

void
SendPicEqi(uint8 Irq);

// 在protected mode里，向两个PIC发出初始化命令(ICW1, 0x11)，这个初始化命令，让PIC_Data等待在接收三个字(ICW2偏移量, ICW3主从PIC这么连接的, ICW4工作模式)
// 强烈建议更改 PIC 的偏移量(也称为重映射 PIC).
// 一个常见的选择是将它们移动到可用范围的开头(IRQ 0..0xF -> INT 0x20..0x2F).

#define ICW1_ICW4	0x01		/* 表示 ICW4 将会存在 */
#define ICW1_SINGLE	0x02		/* 单片 (非级联) 模式 */
#define ICW1_INTERVAL4	0x04		/* 调用地址间隔 4 (8) */
#define ICW1_LEVEL	0x08		/* 电平触发模式 (默认为边沿触发) */
#define ICW1_INIT	0x10		/* 初始化 - 必需! */

#define ICW4_8086	0x01		/* 8086/88 (MCS-80/85) 模式 */
#define ICW4_AUTO	0x02		/* 自动 (正常) EOI */
#define ICW4_BUF_SLAVE	0x08		/* 缓冲模式 / 从片 */
#define ICW4_BUF_MASTER	0x0C		/* 缓冲模式 / 主片 */
#define ICW4_SFNM	0x10		/* 特殊全嵌套模式 (非) */

#define CASCADE_IRQ 2 // 用来表示主IRQ2连接着另一个PIC

void
InitPic(int Offset1, int Offset2);

void
SetIrqMask(int IrqLine);

void
CleanIrqMask(int IrqLine);

// IRQ

typedef struct {
	uint32 gs, fs, es, ds;
	uint32 edi, esi, ebp, esp, ebx, edx, ecx, eax;
	uint32 Vector, ErrorCode;
	uint32 eip, cs, eflags;
} regs;

void
IrqHandle(regs* Regs);

// PIT
typedef struct {
	uint32 Count;
	uint32 Timeout;
	fifo *Fifo;
	uint8 DoneData;
} timer;

#define PIT_CTRL 0x43
#define PIT_CNT0 0x40

void
InitPit();

void
PitHandle();

void
SetTimer(uint32 Timeout, fifo *Fifo, uint8 DoneData);

// Keyboard

// KeyCode
#define LEFT_SHIFT 0x2a
#define RIGHT_SHIFT 0x36
#define LEFT_SHIFT 0x2a
#define RIGHT_SHIFT 0x36
#define CAPSLOCK_MAKECODE 0x3a

// Flags
#define KF0_RSHIFT      (1 << 0)   // 右 Shift 按下
#define KF0_LSHIFT      (1 << 1)   // 左 Shift 按下
#define KF0_CTRLACTIVE  (1 << 2)
#define KF0_ALTACTIVE   (1 << 3)
#define KF0_CAPSACTIVE  (1 << 6)   // CapsLock 切换状态
								   //
// KF1_CAPS 等用于 LED 状态跟踪

typedef struct {
	fifo KeyCodeFifo;
	uint8 Flags;
} keyboard_info;

void
KeyboardHandle(void);

void
KeyboardFlagHandle(uint8 Item, vector *VGACursor);

// Init
void
KernelInitialization(vector *VGACursor);

// E820

// 设置[es:di] = 0x500 设置内存分布项写入的位置（见boot.s）
#define E820ADDRESS 0x500
// 将di写入0x4ec，di的值为内存分布项的长度（见boot.s）
#define E820End_ADDRESS_POINTER 0x4ec

// 根据e820设置的内存分布项结构体
typedef struct e820entry {
	uint32 Base2;
	uint32 Base1;
	uint32 Length2;
	uint32 Length1;
	uint32 Type;
	uint32 Acpi;
} e820entry;

// 一个页占多少字节(4KB)
#define PAGE_BYTE 4096

// 返回总字节需要用多少字节被管理
uint32
CountBitSize(uint32 Length);

// 解析内存分布项，并返回Bitmap所需要的字节数
uint32
E820EntryDecode(uint32 *Base, uint32 *Length);

// Memory Manage

// Bitmap 结构体
typedef struct bitmap {
	uint8 *Buffer;
	uint32 Size;
	uint32 Base, Length;
} bitmap;

// BYTE_GET_BIT 获取一个字节的某一位
#define BYTE_GET_BIT(Byte, Bit)   ((Byte >> Bit) & 1u)

// BYTE_SET_BIT 将一个字节的某一位设置为1
#define BYTE_SET_BIT(Byte, Bit)   (Byte |= 1u << Bit)

// BYTE_CLEAN_BIT 将一个字节的某一位设置为0
#define BYTE_CLEAN_BIT(Byte, Bit) (Byte &= ~(1u << Bit))

// 将某个数组内0~Count字节设置为0, 帮助初始化(没有初始化函数)
uint32
MemorySetZero(void *ArrayAddress, uint32 Count);

// 将Bitmap对应的Page设置为1，成功返回1，否则返回0
uint32
AllocPage(uint32 Page, bitmap Bitmap);

// 将Bitmap对应的Page设置为0，成功返回1，否则返回0
uint32
FreePage(uint32 Page, bitmap Bitmap);

// Paging

// 虚拟地址用10位指向页目录项，2^1024
#define PAGE_DIRECTORY_ENTRY_NUMBER 1024

// 一个页目录项大小为32位
typedef uint32 page_directory_entry;

/*** heap.c ***/

void
InitHeap();

void*
kmalloc(uint32 Size);

void
kfree(void *Pointer);

void
HeapDump(vector* VGACursor);
