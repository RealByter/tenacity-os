#include "multiboot.h"
#include "frame_buffer.h"
#include "serial_port.h"
#include "gdt.h"
#include "keyboard.h"
#include "user_interface.h"
#include "isr.h"
#include "ext2.h"
#include "lapic.h"
#include "ioapic.h"
#include "keyboard.h"
#include "semaphore.h"
#include "filesystem_menu.h"


extern uint8 ap_trampoline_start;
extern uint8 ap_trampoline_end;
uint32 aprunning = 0;

int main(multiboot_info_t *mbd, uint32 magic)
{
  init_gdt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  init();
  ata_init();
  // memcpy((void *)0x8000, (void *)&ap_trampoline_start, 4096);
  init_lapic();
  // initialize_cores();
  // activate_timer();
  // initialize_multitasking();
  init_ioapic();
  init_keyboard();
  ext2_init();
  asm volatile("sti");
  run_filesystem_menu();
  printf("%d, %x, %x, %x", mbd, magic, (mbd->flags >> 6 & 0x1));

  int i;
  for (i = 0; i < mbd->mmap_length;
       i += sizeof(multiboot_memory_map_t))
  {
    multiboot_memory_map_t *mmmt =
        (multiboot_memory_map_t *)(mbd->mmap_addr + i);

    printf("Start Addr Low: %x | Start Addr High: %x | Length Low: %x | Length High: %x | Size: %x | Type: %d\n",
           mmmt->addr_low, mmmt->addr_high, mmmt->len_low, mmmt->len_high, mmmt->size, mmmt->type);

    if (mmmt->type == MULTIBOOT_MEMORY_AVAILABLE)
    {
      /*
       * Do something with this memory block!
       * BE WARNED that some of memory shown as availiable is actually
       * actively being used by the kernel! You'll need to take that
       * into account before writing to memory!
       */
    }
  }

  return 0;
}

extern void ap_startup();

void ap_startup()
{
  set_idt();
  activate_lapic();
  // activate_timer();
  // initialize_multitasking();
  printf("woke up");
  asm volatile("sti");
  aprunning++;
  while (1)
  {
  }
}
