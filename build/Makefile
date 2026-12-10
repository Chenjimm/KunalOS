NASM      := nasm
GCC       := i686-elf-gcc
LD        := i686-elf-ld
OBJCOPY   := i686-elf-objcopy
QEMU      := qemu-system-i386

ROOT      := ..

NASMDEBUGFLAGS := -g -F dwarf -f elf32 -w-reloc-abs-dword -w-reloc-rel-dword
NASMFLAGS := -f elf32 -w-reloc-abs-dword -w-reloc-rel-dword
LDFLAGS   := -m elf_i386 -T linker.ld
GCCFLAGS  := -g -Wall -Wextra -m32 -ffreestanding -fno-pic -fno-stack-protector -fno-builtin  -c

OBJS      := boot.o stage2.o kernel.o VGA.o asmfunc.o serial_port.o asm.o idt.o pic.o irq.o pit.o fifo.o keyboard.o init.o e820.o memory_manage.o heap.o
BOOT_ELF  := boot.elf
BOOT_BIN  := boot.bin
IMAGE     := os.img

IMAGE_SECTORS := 127

.PHONY: all run debug clean

all: $(IMAGE)

# asm file
boot.o: $(ROOT)/boot/boot.s
	$(NASM) $(NASMFLAGS) $< -o $@

stage2.o: $(ROOT)/boot/stage2.s
	$(NASM) $(NASMFLAGS) $< -o $@

asm.o: $(ROOT)/kernel/asm.s
	$(NASM) $(NASMFLAGS) $< -o $@

# c file
kernel.o: $(ROOT)/kernel/kernel.c
	$(GCC) $(GCCFLAGS) $< -o $@

asmfunc.o: $(ROOT)/kernel/asmfunc.c
	$(GCC) $(GCCFLAGS) $< -o $@

VGA.o: $(ROOT)/kernel/VGA.c
	$(GCC) $(GCCFLAGS) $< -o $@

serial_port.o: $(ROOT)/kernel/serial_port.c
	$(GCC) $(GCCFLAGS) $< -o $@

idt.o: $(ROOT)/kernel/idt.c
	$(GCC) $(GCCFLAGS) $< -o $@

pic.o: $(ROOT)/kernel/pic.c
	$(GCC) $(GCCFLAGS) $< -o $@

irq.o: $(ROOT)/kernel/irq.c
	$(GCC) $(GCCFLAGS) $< -o $@

pit.o: $(ROOT)/kernel/pit.c
	$(GCC) $(GCCFLAGS) $< -o $@

fifo.o: $(ROOT)/kernel/fifo.c
	$(GCC) $(GCCFLAGS) $< -o $@

keyboard.o: $(ROOT)/kernel/keyboard.c
	$(GCC) $(GCCFLAGS) $< -o $@

init.o: $(ROOT)/kernel/init.c
	$(GCC) $(GCCFLAGS) $< -o $@

e820.o: $(ROOT)/kernel/e820.c
	$(GCC) $(GCCFLAGS) $< -o $@

memory_manage.o: $(ROOT)/kernel/memory_manage.c
	$(GCC) $(GCCFLAGS) $< -o $@

heap.o: $(ROOT)/kernel/heap.c
	$(GCC) $(GCCFLAGS) $< -o $@

$(BOOT_ELF): $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

$(BOOT_BIN): $(BOOT_ELF)
	$(OBJCOPY) -O binary $< $@

$(IMAGE): $(BOOT_BIN)
	dd if=/dev/zero of=$@ bs=512 count=$(IMAGE_SECTORS)
	dd if=$(BOOT_BIN) of=$@ conv=notrunc
	@echo "built $@"

run: $(IMAGE)
	$(QEMU) -m 4G --display cocoa,zoom-to-fit=on -full-screen -drive format=raw,file=$(IMAGE) -serial stdio

debug: $(IMAGE)
	$(QEMU) -drive format=raw,file=$(IMAGE) -s -S

clean:
	rm -f $(OBJS) $(BOOT_ELF) $(BOOT_BIN) $(IMAGE)
