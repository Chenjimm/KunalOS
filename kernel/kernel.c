#include "../include/kernel.h"

extern timer Timer;
extern keyboard_info KeyboardInfo;

extern const char keymap_shift[128];
extern const char keymap_normal[128];

void EnablePaging(uint32 *PageDirectory);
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
 *
 * 当更改PDT或PTE的映射时，要使用invlpg指令使TLB的Entry无效
 *
 * 启动分页机制:
 *	1. 让cr3指向页目录
 *	2. 将cr0的最高位设置为0
 *	3. 将cr4第4位设置为1
 *
 * 开启恒等分页流程:	(恒等分页：虚拟地址=物理地址, 最初始的分页)
 *	1. 先创建页目录
 * 	2. 启动分页机制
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
	// 恒等分页的页目录项
	// 位	    名称	        含义
	// 31:12	页表物理地址	页表的物理基址（4KB 对齐，低 12 位恒为 0）
	// 11:9		AVL				留给操作系统自由使用，CPU 不解释
	// 8	    G	            此形态下被忽略；4KB 页的 global 属性看 PTE 的 G 位
	// 7	    PS				必须为 0，表示“下面还有一级页表”
	// 6	    —	            忽略/未定义（D 位只在 4MB 页里有意义）
	// 5	    A	            Accessed，CPU 通过该项访问过页表时置 1
	// 4	    PCD				1 = 禁止缓存（针对该页表）
	// 3	    PWT	          	1 = 写直达（write-through），0 = 写回（write-back）
	// 2	    U/S	          	0 = 仅特权态（CPL 0-2）；1 = 用户态（CPL 3）也可访问
	// 1	    R/W	          	0 = 只读；1 = 可读写
	// 0	    P	            1 = 该项有效；0 = 不存在，访问触发 #PF
	PageDirectory[0] = 0x00000083; // 0~0x3FFFF
	EnablePaging(PageDirectory);

	InitHeap();

#define STRESS_COUNT 16
	void *Ptrs[STRESS_COUNT];

	// 分配 16 块，并写入首尾标记
	for(uint32 i = 0; i < STRESS_COUNT; i++)
	{
		Ptrs[i] = kmalloc((i + 1) * 8);
		((uint8*)Ptrs[i])[0] = (uint8)(i + 1);
		((uint8*)Ptrs[i])[(i + 1) * 8 - 1] = (uint8)(0xA0 + i);
	}

	// 检查块之间没有重叠
	uint32 Corrupt = 0;
	for(uint32 i = 0; i < STRESS_COUNT; i++)
	{
		if(((uint8*)Ptrs[i])[0] != (uint8)(i + 1) ||
		   ((uint8*)Ptrs[i])[(i + 1) * 8 - 1] != (uint8)(0xA0 + i))
			Corrupt++;
	}
	SerialPrintf("Corrupt=%d\n", Corrupt);

	// 先释放奇数块，再释放偶数块
	for(uint32 i = 1; i < STRESS_COUNT; i += 2) kfree(Ptrs[i]);
	for(uint32 i = 0; i < STRESS_COUNT; i += 2) kfree(Ptrs[i]);
	SerialPrintf("--- stress: all freed ---\n");
	HeapDump();

	// 申请整个堆，再确认下一次分配失败
	void *All  = kmalloc(0x2FFFF0);
	void *None = kmalloc(8);
	SerialPrintf("All=0x%x None=0x%x\n", (uint32)All, (uint32)None);
	kfree(All);

	SerialPrintf("--- exact fit freed ---\n");
	HeapDump();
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
