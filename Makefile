OBJECTS = loader.o kmain.o io.o fb.o serial.o log.o gdt.o gdt_asm.o idt.o idt_asm.o pic.o keyboard.o pfa.o kheap.o tss.o tss_asm.o user_enter.o syscall.o fs.o vfs.o initfs.o devfs.o exceptions.o process.o context_switch.o timer.o ramfs.o
CC = gcc
CFLAGS = -m32 -nostdlib -fno-builtin -fno-stack-protector \
	-nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c 
LDFLAGS = -T link.ld -melf_i386
AS = nasm
ASFLAGS = -f elf

USER_CFLAGS = -m32 -ffreestanding -fno-builtin -fno-pie -fno-stack-protector \
              -fno-asynchronous-unwind-tables -fcf-protection=none \
              -fno-tree-loop-distribute-patterns -mpreferred-stack-boundary=2 \
              -Os -Wall -Wextra -Werror

USER_PROGS = shell hello counter crash badptr sleeper
DATA_FILES = hello.txt readme.txt

all: os.iso

crt0.o: crt0.s
	nasm -f elf crt0.s -o crt0.o

# C source -> object (.uo avoids clashing with the kernel's %.o rule)
%.uo: %.c ulib.h
	gcc $(USER_CFLAGS) -c $< -o $@

.SECONDARY:

# link at address 0 with the startup stub first
%.elf: crt0.o %.uo user.ld
	ld -T user.ld -melf_i386 crt0.o $*.uo -o $@

# strip to a flat binary
$(USER_PROGS): %: %.elf
	objcopy -O binary $< $@

mkfs: mkfs.c fs.h
	gcc -o mkfs mkfs.c

#-x for progs, -d for data

fs.img: mkfs $(USER_PROGS) $(DATA_FILES)
	./mkfs fs.img -x $(USER_PROGS) -d $(DATA_FILES)

kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

os.iso: kernel.elf fs.img
	mkdir -p iso/boot iso/modules
	cp kernel.elf iso/boot/kernel.elf
	cp fs.img iso/modules/fs.img
	genisoimage -R		\
		-b boot/grub/stage2_eltorito	\
		-no-emul-boot			\
		-boot-load-size 4		\
		-A os				\
		-input-charset utf8		\
		-quiet				\
		-boot-info-table		\
		-o os.iso			\
		iso

run: os.iso
	bochs -f bochsrc.txt

%.o: %.c
	$(CC) $(CFLAGS)  $< -o $@

%.o: %.s
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -rf *.o *.uo *.elf os.iso fs.img $(USER_PROGS)

.PHONY: all run clean