SRC_KERNEL_C := $(shell find kernel -name "*.c")
SRC_KERNEL_ASM := $(shell find kernel -name "*.asm")

SRC_USER_C := $(shell find userspace -name "*.c")
SRC_USER_ASM := $(shell find userspace -name "*.asm")

OBJ_KERNEL_C := $(SRC_KERNEL_C:.c=.o)
OBJ_KERNEL_ASM := $(SRC_KERNEL_ASM:.asm=.o)

OBJ_USER_C := $(SRC_USER_C:.c=.o)
OBJ_USER_ASM := $(SRC_USER_ASM:.asm=.o)

OBJ_C := $(OBJ_KERNEL_C) $(OBJ_USER_C)
OBJ_ASM := $(OBJ_KERNEL_ASM) $(OBJ_USER_ASM)

OBJS := $(OBJ_ASM) $(OBJ_C)

CFLAGS := -ffreestanding -nostdlib -fno-pic -Iinclude
ASFLAGS := -f elf32
LDFLAGS := -n -T kernel/linker.ld
CC := i686-linux-gnu-gcc
LD := i686-linux-gnu-ld
NASM := nasm
TARGET := kernel/iso/boot/kernel.elf
ISO_OUTPUT := iso_output

all: $(TARGET) build_iso build_example_bin drive

build_example_bin:
	toolchain/usr/bin/musl-gcc -static -o elf/elf elf/elf.c

toolchain:
	rm -rf toolchain && \
	mkdir -p toolchain/usr && \
	cd toolchain && \
	wget https://musl.libc.org/releases/musl-1.2.6.tar.gz && \
	tar -xvf musl-1.2.6.tar.gz && \
	cd musl-1.2.6 && \
	./configure --host=i686-linux-gnu --prefix="$$(pwd)/../usr" && \
	make && \
	make install

build_iso:
	mkdir -p $(ISO_OUTPUT)
	grub-mkrescue -o $(ISO_OUTPUT)/penguinux.iso kernel/iso

clean:
	rm -rf $(OBJS) $(ISO_OUTPUT) $(TARGET) elf/*.o elf/elf disk.img disk.qcow2

run:
	@qemu-system-i386 -m 4G -cpu core2duo -serial stdio -drive file=disk.img,format=raw,if=ide -cdrom $(ISO_OUTPUT)/penguinux.iso -boot d

drive:
	@dd if=/dev/zero of=disk.img bs=1M count=256
	@mkfs.fat -F 32 disk.img
	@mmd -i disk.img ::/bin
	@mcopy -i disk.img elf/elf ::/bin/init
	@echo "Use mcopy -i disk.img (file path) ::/bin/init to copy your own elf with name /bin/init"
	@qemu-img convert -f raw -O qcow2 disk.img disk.qcow2

$(TARGET): $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.asm
	$(NASM) $(ASFLAGS) $< -o $@

.PHONY: build_iso all clean
