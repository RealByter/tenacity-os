#include "frame_buffer.h"
#include "serial_port.h"
#include "gdt.h"
#include "keyboard.h"
#include "user_interface.h"
#include "isr.h"
#include "timer.h"
#include "ext2.h"
#include "scheduler.h"

/* The I/O ports */
#define FB_COMMAND_PORT 0x3D4
#define FB_DATA_PORT 0x3D5

/* The I/O port commands */
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND 15

#define FB_GREEN 2
#define FB_BLACK 0

#define BUFFER_LEN 64

extern uint32 ap_trampoline_start;
extern uint32 ap_trampoline_end;

void main1()
{
  int i = 10;
  while(1)
  {
    printf("main %d", i);
    i++;
    // yield();
  }
}

void main2()
{
  int i = 20;
  while(1)
  {
    printf("main %d", i);
    i++;
    // yield();
  }
}

volatile uint8 aprunning = 0;

int main()
{
  init_gdt();
  // init_idt();
  clear_screen();
  isr_install();
  serial_configure(SERIAL_COM1_BASE, Baud_115200);
  init();
  ata_init();
  clear_screen();
  
  memcpy((void*)0x8000, (void*)ap_trampoline_start, 4096);

  // ext2_firstInit();
  ext2_init();
  printf("trampoline code: %d\n", ap_trampoline_start);
  // uint32 eax, edx;
  // uint32 ecx = 0x1B;
  // asm volatile("rdmsr" : "=a" (eax), "=d" (edx) : "c" (ecx));

  // // uint32 lapic_base_address = (eax >> 12);
  // // uint32* lapic_id = lapic_base_address + 0x20;
  // // printf("%d", *lapic_id);

  // uint32 bsp_flag = (eax >> 8) & 0x01;
  // printf("%d", bsp_flag);

  for(;;)
  {
    asm("hlt");
  }
  //asm volatile ("int $33");

  return 0;
}

extern void ap_startup(uint32 apicid);
void ap_startup(uint32 apicid)
{
  aprunning++;
  while(1);
}