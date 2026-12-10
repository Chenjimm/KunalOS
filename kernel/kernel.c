#include "../include/kernel.h"

extern timer Timer;
extern keyboard_info KeyboardInfo;

extern const char keymap_shift[128];
extern const char keymap_normal[128];

void EnablePaging(uint32 PageDirectory);
void UnableTLBVirtualAddress(uint32 *VirtualAddress);

/* 
 * 分页:
 *	虚拟地址通过MMU转换成物理地址，而MMU又是通过操作系统创立的页表作为依据转换.
 * 	为每个进程建立一个页表，切换进程时将页表寄存器的基地址寄存器指向页表.
 * 	如果MMU未击中，则发起一个页错误中断
 *
 * 在x86的分页:
 *	一个虚拟地址分为
 *		1: Page Offset			12bit
 *		2: Page Frame Enrty		10bit
 *		1: Page Directory Entry	10bit
 *
 *	cr3寄存器的20位指向一个Page Directory，翻译地址流程:
 *
 *	cr3->Page Directory
 *	Page Directory Entry -> Page Frame
 *	Page Frame Entry -> Page
 *	Page + Offset = 物理地址
 *
 *	一个页目录项 / 页表项都是32bit(4B):
 *		1. 页表项 / 页帧号		20bit
 *		2. 访问权限 / 其他配置	12bit

 * 当更改PDT或PTE的映射时，要使用invlpg指令使TLB的Entry无效
 *
 * 启动分页机制:
 *	1. 让cr3指向页目录
 *	2. 将cr0的最高位设置为0
 *	3. 将cr4第4位设置为1
 *
 * 开启恒等分页流程:	(恒等分页：虚拟地址=物理地址, 最初始的分页)
 *	1. 先使用创建页目录
 * 	2. 启动分页机制
 */

/*
 * 
 * 
 * 
 *
 *
 *
 *
 *
 *
 *
 *
 */

void
kernel_main()
{
	CloseBIOSCursor();
	vector VGACursor = {0, 0};
	VGAClearScreen(&VGACursor);
	
	VGAPrintf(&VGACursor, "Hello, %s!\n", "KunalOS");
	KernelInitialization(&VGACursor);

	// init buffer
	uint8 TimeoutBuffer[8] = {};
	fifo TimeoutFifo = {};
	FifoInitialization(&TimeoutFifo, TimeoutBuffer, 8);

	uint8 KeyCodeBuffer[256] = {};
	FifoInitialization(&KeyboardInfo.KeyCodeFifo, KeyCodeBuffer, 256);
	
	bitmap Bitmap;
	Bitmap.Size = E820EntryDecode(&Bitmap.Base, &Bitmap.Length);
	uint8 Buffer[Bitmap.Size]; 
	Bitmap.Buffer = Buffer;
	VGAPrintf(&VGACursor, "Size %d\n", Bitmap.Size);
	MemorySetZero(Bitmap.Buffer, Bitmap.Size);
	VGAPrintf(&VGACursor, "AllocPage 1      : %U\n", AllocPage(1, Bitmap));
	VGAPrintf(&VGACursor, "AllocPage 1 Again: %U\n", AllocPage(1, Bitmap));
	VGAPrintf(&VGACursor, "AllocPage 982681 : %U\n", AllocPage(982681, Bitmap));
	VGAPrintf(&VGACursor, "FreePage 1       : %U\n", FreePage(1, Bitmap));
	VGAPrintf(&VGACursor, "FreePage 2       : %U\n", FreePage(2, Bitmap));
	VGAPrintf(&VGACursor, "FreePage 999999 : %U\n", FreePage(999999, Bitmap));
	VGAPrintf(&VGACursor, "AllocPage 1      : %U\n", AllocPage(1, Bitmap));

	// 创建一个页目录, 用MemorySetZero()初始化它
	__attribute__((aligned(4096)))
	page_directory_entry PageDirectory[PAGE_DIRECTORY_ENTRY_NUMBER];
	MemorySetZero(PageDirectory, 4 * PAGE_DIRECTORY_ENTRY_NUMBER);

	// 启用分页机制
	PageDirectory[0] = 0x00000083; // 0~0x3FFFF
	uint32 PageDirectoryphys = (uint32)PageDirectory;
	EnablePaging(PageDirectoryphys);

	for(;;)
	{
		asm volatile("cli");
		if(TimeoutFifo.ItemCount == 0 && KeyboardInfo.KeyCodeFifo.ItemCount == 0)
		{
			asm volatile("sti");
			asm volatile("hlt");
		}
		else
		{
			if(TimeoutFifo.ItemCount > 0)
			{
				uint8 Item;
				FifoGetItem(&TimeoutFifo, &Item);
				VGAPrintf(&VGACursor, "Timer %d has expired\n", Item);
			}
			if(KeyboardInfo.KeyCodeFifo.ItemCount > 0)
			{
				uint8 Item;
				FifoGetItem(&KeyboardInfo.KeyCodeFifo, &Item);
				KeyboardFlagHandle(Item, &VGACursor);
			}
		}
	}
}
