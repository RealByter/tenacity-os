#ifndef INCLUDE_KEYBOARD_H
#define INCLUDE_KEYBOARD_H
#pragma once

#include "types.h"

#define KB_DATA_PORT 0x60
#define KB_COMMAND_PORT 0x64
#define KB_STATUS_PORT 0x64

#define MAX_KB_BUFFER_SIZE 256
#define KB_BREAK_CODE 0x80

#define KB_SHIFT_MASK 1
#define KB_CTRL_MASK 2
#define KB_ALT_MASK 3
#define KB_CAPS_LOCK_MASK 4
#define KB_RSHIFT_MASK 5

#define KB_SHIFT_CODE 0x2A
#define KB_CTRL_CODE 0x1D
#define KB_ALT_CODE 0x38
#define KB_CAPS_LOCK_CODE 0x3A
#define KB_RSHIFT_CODE 0X36
#define KB_LEFT_CODE 0x4B
#define KB_RIGHT_CODE 0x4D
#define KB_ENTER_CODE 0x1C


typedef struct key_event_t
{
  uint8 code;
  uint8 status_mask;
} key_event_t;

void init_keyboard(uint32 target_core);
uint8 is_buffer_empty();
key_event_t pop_key();
void clean_buffer();

#endif /* INCLUDE_KEYBOARD_H */
