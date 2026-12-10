#include "../include/kernel.h"

/*** heap.c ***/
// 当内核需要堆内存，在heap.c实现在物理地址1M~4M内使用堆内存的接口.
// 将堆指针初始化，指向1M内核堆内存起始处
// kmalloc负责分配内存，分配的内存 = 请求字节数按8字节向上对齐。
// kfree负责释放内存（未实现）

// 堆的分布 1M~4M
#define HEAP_START 0x100000u
#define HEAP_END   0x400000u

/*** 堆指针 ***/
// 指向下一次分配内存时内存的起始地址
static uint32 HeapPointer;

/*** 初始化堆 ***/
// 将堆指针指向内核堆的起始位置
void
InitHeap()
{
	HeapPointer = HEAP_START;

	return;
}

/*** 分配内存 ***/
// 计算要分配的内存，如果请求为0或内存不足返回0
// 要分配的内存会按 8 字节向上取整
// 返回堆指针，堆指针会指向下一次分配内存的起始地址
void*
kmalloc(uint32 Size)
{
	if((Size == 0) || (Size > HEAP_END - HeapPointer)) return(0);
	Size = ((Size + 7) / 8) * 8;
	if(Size > HEAP_END - HeapPointer) return(0);

	uint32 OldHeapPointer = HeapPointer; HeapPointer += Size;
	return (uint32*)OldHeapPointer;
}

/*** 释放内存 ***/
void
kfree(uint32 *Pointer)
{
	(void)Pointer;
}
