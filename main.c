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

int main()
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
