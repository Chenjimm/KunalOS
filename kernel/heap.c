#include "../include/kernel.h"

/*** heap.c ***/
// 当内核需要堆内存，在heap.c实现在物理地址1M~4M内使用堆内存的接口.
// 将堆初始化，指向1M内核堆内存起始处
// kmalloc负责分配内存，分配的内存 = 请求字节数按8字节向上对齐。
// kfree负责释放内存（未实现）

// 堆的分布 1M~4M
#define HEAP_START 0x100000u
#define HEAP_END   0x400000u

// 堆块结构体
typedef struct heap_block{
	uint32 Size;
	uint32 Free;
	struct heap_block* Next;
	struct heap_block* Prev;
} heap_block;

/*** 堆指针 ***/
// 指向下一次分配内存时内存的起始地址
static heap_block* HeapHead;

/*** 初始化堆 ***/
// 堆内存起始位置建立一个块
void
InitHeap()
{
	HeapHead = (heap_block*)HEAP_START;
	HeapHead->Size = HEAP_END - HEAP_START - sizeof(heap_block);
	HeapHead->Free = 1;
	HeapHead->Next = 0;
	HeapHead->Prev = 0;

	return;
}

/*** 分配内存 ***/
// 计算要分配的内存，如果请求为0或内存不足返回0
// 要分配的内存会按 8 字节向上取整
// 返回堆指针，堆指针会指向下一次分配内存的起始地址
void*
kmalloc(uint32 Size)
{
	if(Size == 0) return(0);
	Size = ((Size + 7) / 8) * 8;

	heap_block* HeapPointer = HeapHead;
	while(HeapPointer)
	{
		if((HeapPointer->Free) && (HeapPointer->Size >= Size))
		{
			// 计算分配后还剩下多少内存，依据剩余空间判断是否要新建一个块
			uint32 RemainingSpace = HeapPointer->Size - Size; // 剩余空间 = 堆大小 - 分配空间大小
			if(RemainingSpace >= sizeof(heap_block) + 8) // 如果剩余空间还可以放下一个堆块和一个最小分配空间.
			{
				// 新建一个堆块
				// 新块的地址 = 堆指针 + 堆块大小 + 分配新内存大小
				heap_block* NewHeapBlockPointer = (heap_block*)((uint8*)HeapPointer + sizeof(heap_block) + Size);
				// 新块的大小，剩余空间 - 块大小
				NewHeapBlockPointer->Size = (uint32)(RemainingSpace - sizeof(heap_block));
				NewHeapBlockPointer->Free = 1;
				// 在链表中插入新块
				NewHeapBlockPointer->Next = HeapPointer->Next;
				// 如果新块前的块不为空，则将前块的Prev指向新块
				if(NewHeapBlockPointer->Next) NewHeapBlockPointer->Next->Prev = NewHeapBlockPointer;
				NewHeapBlockPointer->Prev = HeapPointer;
				HeapPointer->Next = NewHeapBlockPointer;
			}
			HeapPointer->Size = Size;
			HeapPointer->Free = 0;
			return (void*)((uint8*)HeapPointer + sizeof(heap_block));
		}
		else
		{
			HeapPointer = HeapPointer->Next;
		}
	}

	return 0;
}

/*** 释放内存 ***/
void
kfree(void *Pointer)
{
	if(!Pointer) return;
	heap_block* HeapPointer = (heap_block*)((uint8*)Pointer - sizeof(heap_block));
	HeapPointer->Free = 1;

	// 向后合并
	if((HeapPointer->Next) && (HeapPointer->Next->Free))
	{
		// 将下一个块合并
		heap_block* Next = HeapPointer->Next;
		// HeapPointer += 下一个堆块内存的大小 + 块大小
		HeapPointer->Size += Next->Size + sizeof(heap_block);
		HeapPointer->Next = Next->Next;
		// 将下一个堆块的Prev指向 HeapPointer
		if(HeapPointer->Next) HeapPointer->Next->Prev = HeapPointer;
	}

	// 向前合并
	if((HeapPointer->Prev) && (HeapPointer->Prev->Free))
	{
		heap_block* Prev = HeapPointer->Prev;
		Prev->Size += HeapPointer->Size + sizeof(heap_block);
		Prev->Next = HeapPointer->Next;
		if(Prev->Next) Prev->Next->Prev = Prev;
	}
}

/*** 调试 ***/
// 将堆块全部打印出来
void
HeapDump(vector* VGACursor)
{
	int32 Index = 0;
	for(heap_block* HeapPointer = HeapHead; HeapPointer != 0; HeapPointer = HeapPointer->Next)
	{
		VGAPrintf(VGACursor, "[%d] Block: 0x%x Size: 0x%x Free: %d\n", Index, HeapPointer, HeapPointer->Size, HeapPointer->Free);
		SerialPrintf("[%d] Block: 0x%x Size: 0x%x Free: %d\n", Index++, HeapPointer, HeapPointer->Size, HeapPointer->Free);
	}
}
