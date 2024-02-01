#include "user_interface.h"

void printf(const char *str, ...)
{
  void **arg = (void **)&str + 1;
  for (char *p = str; *p; p++)
  {
    if (*p != '%')
    {
      fb_write_char(*p);
      serial_write_byte(SERIAL_COM1_BASE, *p);
      continue;
    }

    switch (*++p)
    {
    case 'd':
      printInt(*(uint32 *)arg++);
      break;
    case 'x':
      printHex(*(uint32 *)arg++);
      break;
    case 's':
      printString(*(char **)arg++);
      break;
    case 'c':
      serial_write_byte(SERIAL_COM1_BASE, *(char *)arg);
      fb_write_char(*(char *)arg++);
      break;
    case '%':
      serial_write_byte(SERIAL_COM1_BASE, '%');
      fb_write_char('%');
      break;
    default:
      serial_write_byte(SERIAL_COM1_BASE, *p);
      fb_write_char(*p);
      break;
    }
  }
}

void scanf(const char *str, ...)
{
  void **arg = (void **)&str + 1;

  while (*str != '\0')
  {
    if (*str != '%')
    {
      scanChar();
      str++;
      continue;
    }

    str++;
    switch (*str)
    {
    case 'd':
    {
      int *value = (int *)*arg;
      *value = scanInt();
      arg = (void **)((int *)arg + 1);
      break;
    }
    case 's':
    {
      char *value = (char *)*arg;
      scanString(value);
      arg = (void **)((char *)arg + 1);
      break;
    }
    case 'c':
    {
      char *value = (char *)*arg;
      *value = scanChar();
      arg = (void **)((char *)arg + 1);
      break;
    }
    }
    str++;
  }
}

void printString(const char *str)
{
  unsigned int currentPos = 0;
  while (str[currentPos])
  {
    serial_write_byte(SERIAL_COM1_BASE, str[currentPos]);
    fb_write_char(str[currentPos++]);
  }
}

void printInt(uint32 number)
{
  char numInStr[MAX_INT_SIZE] = {0};
  uint32 currentDigit = 0;
  if (number < 0)
  {
    serial_write_byte(SERIAL_COM1_BASE, '-');
    fb_write_char('-');
    number *= -1;
  }
  if (!number)
  {
    serial_write_byte(SERIAL_COM1_BASE, '0');
    fb_write_char('0');
  }
  while (number)
  {
    numInStr[currentDigit++] = number % 10 + '0';
    number /= 10;
  }
  for (int i = currentDigit - 1; i >= 0; i--)
  {
    serial_write_byte(SERIAL_COM1_BASE, numInStr[i]);
    fb_write_char(numInStr[i]);
  }
}

char DEC_TO_HEX[16] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'};

void printHex(uint32 number)
{
  char numInStr[MAX_INT_SIZE] = {0};
  uint32 currentDigit = 0;

  serial_write_byte(SERIAL_COM1_BASE, '0');
  serial_write_byte(SERIAL_COM1_BASE, 'x');
  fb_write_char('0');
  fb_write_char('x');

  if (!number)
  {
    serial_write_byte(SERIAL_COM1_BASE, '0');
    fb_write_char('0');
  }
  while (number)
  {
    numInStr[currentDigit++] = DEC_TO_HEX[number % 16];
    number /= 16;
  }
  for (int i = currentDigit - 1; i >= 0; i--)
  {
    serial_write_byte(SERIAL_COM1_BASE, numInStr[i]);
    fb_write_char(numInStr[i]);
  }
}

char unshifted_chars[] = {
    0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', 0, 0, 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n', 'a', 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, 0, 0, ' '};

char shifted_chars[] = {
    0, 0, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', 0, 0, 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n', 'A', 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, 0, 0, ' '};

char convert_key_event_to_ascii(key_event_t event)
{
  char ascii = ' ';
  if ((event.status_mask & (1 << KB_SHIFT_MASK)) || (event.status_mask & (1 << KB_RSHIFT_MASK))) // shift key pressed
  {
    ascii = shifted_chars[event.code];
    if ('A' >= ascii && ascii <= 'Z' && (event.status_mask & (1 << KB_CAPS_LOCK_MASK))) // caps lock on and letter pressed
    {
      ascii = unshifted_chars[event.code]; // lower case instead
    }
  }
  else
  {
    ascii = unshifted_chars[event.code];
    if ('a' >= ascii && ascii <= 'z' && (event.status_mask & (1 << KB_CAPS_LOCK_MASK))) // caps lock on and letter pressed
    {
      ascii = shifted_chars[event.code]; // upper case instead
    }
  }
  return ascii;
}

void scanString(char *str)
{
  char temp_for_insertion[BUFFER_LEN];
  key_event_t cur_key_event;
  char cur_ascii = ' ';
  uint32 relative_cursor = 0;
  uint32 cur_length = 0;

  while (cur_length < BUFFER_LEN)
  {
    if (is_buffer_empty())
      continue;

    cur_key_event = pop_key();

    if (cur_key_event.code == 0xE)
    {
      if (relative_cursor > 0)
      {
        cur_length--;
        relative_cursor--;
        fb_delete_char();
      }
    }
    else if (cur_key_event.code == KB_LEFT_CODE)
    {
      if (relative_cursor > 0)
      {
        relative_cursor--;
        fb_cursor_back();
      }
    }
    else if (cur_key_event.code == KB_RIGHT_CODE)
    {
      if (relative_cursor < cur_length)
      {
        relative_cursor++;
        fb_cursor_forward();
      }
    }
    else // until now it has been special operations
    {
      cur_ascii = convert_key_event_to_ascii(cur_key_event);
      fb_write_char(cur_ascii);

      if (cur_ascii == '\n')
      {
        break;
      }

      // Update the console correctly when inserting
      fb_write(str + relative_cursor, cur_length - relative_cursor);
      for (uint16 i = 0; i < cur_length - relative_cursor; i++)
      {
        fb_cursor_back();
      }

      // Got to have a temp buffer in order to not duplicate one character when copying
      memcpy(temp_for_insertion, str + relative_cursor, cur_length - relative_cursor);
      memcpy(str + relative_cursor + 1, temp_for_insertion, cur_length - relative_cursor);

      cur_length++;
      str[relative_cursor++] = cur_ascii;
    }
  }
  str[cur_length] = 0;
  return;
}

int scanInt()
{
  unsigned char current_ascii_char = 0;
  unsigned int current_length = 0;
  unsigned char isNegative = 0;
  int result = 0;

  while (current_length <= MAX_INT_SIZE)
  {
    current_ascii_char = scanChar();
    if (!current_length && current_ascii_char == '-')
    {
      ++isNegative;
    }
    else if (current_ascii_char < '0' || current_ascii_char > '9')
    {
      break;
    }
    else
    {
      result *= 10;
      result += current_ascii_char - '0';
      ++current_length;
    }
  }

  if (isNegative)
  {
    result *= -1;
  }
  return result;
}

unsigned char scanChar()
{
  unsigned char scan_code = 0;
  unsigned char letter = 0;
  while (letter == 0)
  {
    while (!(inb(0x64) & 0x01))
      ;
    // scan_code = keyboard_read_scan_code();
    // letter = keyboard_scan_code_to_ascii(scan_code);
  }
  fb_write_char(letter);
  return letter;
}