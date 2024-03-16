#include "io.h"
#include "keyboard.h"
#include "ioapic.h"
#include "isr.h"
#include "user_interface.h"
#include "heap.h"

key_event_t keyboard_buffer[MAX_KB_BUFFER_SIZE];
uint8 buf_len = 0;
uint8 current_modifiers = 0;

void keyboard_driver()
{
  uint32 scan_code = inb(KB_DATA_PORT);

  if (scan_code == 0xE0) // prefix - right now doesn't matter to us
  {
    return;
  }

  if (!(scan_code & KB_BREAK_CODE)) // MAKE CODE (press)
  {
    switch (scan_code)
    {
    case KB_SHIFT_CODE:
      current_modifiers |= 1 << KB_SHIFT_MASK;
      break;
    case KB_CTRL_CODE:
      current_modifiers |= 1 << KB_CTRL_MASK;
      break;
    case KB_ALT_CODE:
      current_modifiers |= 1 << KB_SHIFT_MASK;
      break;
    case KB_CAPS_LOCK_CODE:
      current_modifiers ^= 1 << KB_CAPS_LOCK_MASK;
      break;
    case KB_RSHIFT_CODE:
      current_modifiers |= 1 << KB_RSHIFT_MASK;
      break;
    default:
      buf_len = (buf_len + 1) % MAX_KB_BUFFER_SIZE; // reset upon full
      keyboard_buffer[buf_len - 1].code = scan_code;
      keyboard_buffer[buf_len - 1].status_mask = current_modifiers;
    }
  }
  else // BREAK CODE (release)
  {
    switch (scan_code ^ KB_BREAK_CODE) // without the break code
    {
    case KB_SHIFT_CODE:
      current_modifiers &= ~(1 << KB_SHIFT_MASK);
      break;
    case KB_CTRL_CODE:
      current_modifiers &= ~(1 << KB_CTRL_MASK);
      break;
    case KB_ALT_CODE:
      current_modifiers &= ~(1 << KB_SHIFT_MASK);
      break;
    case KB_RSHIFT_CODE:
      current_modifiers &= ~(1 << KB_RSHIFT_MASK);
      break;
    }
  }
}

void init_keyboard(uint32 target_core)
{
  register_interrupt_handler(IRQ1, keyboard_driver);
  ioapic_write(0x12, IRQ1, target_core << 24);
}

uint8 is_buffer_empty()
{
  return !buf_len;
}

key_event_t pop_key()
{
  // It shouldn't even pop if the buffer is empty but just in case
  if(buf_len == 0)
  {
    return keyboard_buffer[0];
  }

  return keyboard_buffer[--buf_len];
}

void clean_buffer()
{
  for(; buf_len > 0 && keyboard_buffer[buf_len - 1].code == KB_ENTER_CODE; buf_len--)
  {
  }
}