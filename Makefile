OBJECTS = loader.o trampoline_code.o main.o io.o lapic.o scheduler.o bitmap.o spinlock.o semaphore.o hhdm.o pmm.o vfs.o vmm_pte.o vmm_pde.o vmm.o system_api.o ipc.o filesystem_menu.o ioapic.o paging.o timer.o heap.o frame_buffer.o serial_port.o gdt_asm.o gdt.o isr_asm.o elf.o isr.o idt.o idt_asm.o scheduler_asm.o keyboard.o user_interface.o string.o ide.o ext2.o
CC = gcc
CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -c -g -mpreferred-stack-boundary=2
LDFLAGS = -T link.ld -melf_i386
AS = nasm
ASFLAGS = -f elf
all: kernel.elf
kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf
os.iso: kernel.elf
	cp kernel.elf iso/boot/kernel.elf
	grub-mkrescue -o os.iso iso

run: os.iso
	# bochs -f bochsrc.txt -q
	# you can also log to the console instead of com1.log by changing -serial file:com1.log to -serial mon:stdio
	# qemu-system-x86_64 -boot d -trace "apic*" -d int -s -kernel kernel.elf -m 512 -serial file:com1.log -drive format=raw,file=disk.img -smp 2
	qemu-system-x86_64 -boot d -d int -s -cdrom os.iso -m 3G -M smm=off -serial file:com1.log -drive format=raw,file=c.img -smp 2
	
%.o: %.c
	$(CC) $(CFLAGS) $< -o $@
%.o: %.s
	$(AS) $(ASFLAGS) $< -o $@
clean:
	rm -rf *.o kernel.elf os.iso