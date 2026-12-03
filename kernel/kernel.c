#include "../include/kernel.h"

// 8259 PIC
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
SendPicEqi(uint8 Irq)
{
	if(Irq >= 8) outb(PIC2_COMMAND, EQI);
	outb(PIC1_COMMAND, EQI);
}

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
	outb(PIC1_DATA, 0);
	outb(PIC2_DATA, 0);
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
	Value = inb(Port) | ~(1 << IrqLine);
	outb(Port, Value);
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
