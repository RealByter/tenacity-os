#include "io.h"
#include "keyboard.h"
#include "ioapic.h"
#include "isr.h"
// #include "user_interface.h" // some reason when I include it doesn't work

key_event_t keyboard_buffer[MAX_KB_BUFFER_SIZE];
uint8 buf_position = 0;

void keyboard_driver()
{
  uint32 scan_code = inb(KB_DATA_PORT);
  keyboard_buffer[buf_position].code = scan_code;
  buf_position = (buf_position + 1) % MAX_KB_BUFFER_SIZE;
  for(int i = 0; i < buf_position; i++)
  {
    printf("scan_code %d: %x ", i, keyboard_buffer[i].code);
  }
  printf("\n");
  // uint32 scan_code = inb(0x60);
  printf("");
}

void init_keyboard()
{
  register_interrupt_handler(IRQ1, keyboard_driver);
  ioapic_write(0x12, IRQ1, 0);
}