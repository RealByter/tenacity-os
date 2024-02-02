#include "io.h"

void io_wait()
{
  asm volatile("outb %%al, $0x80" : : "a"(0));
}
void outb(uint16 port, uint8 value)
{
  asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}
uint8 inb(uint16 port)
{
  uint8 value;
  asm volatile("inb %1, %0"
               : "=a"(value)
               : "Nd"(port));
  return value;
}
void outw(uint16 port, uint16 value)
{
  asm volatile("outw %0, %1" : : "a"(value), "Nd"(port));
}
uint16 inw(uint16 port)
{
  uint16 value;
  asm volatile("inw %1, %0"
               : "=a"(value)
               : "Nd"(port));
  return value;
}
void outl(uint16 port, uint32 value)
{
  asm volatile("outl %0, %1" : : "a"(value), "Nd"(port));
}
uint32 inl(uint16 port)
{
  uint32 value;
  asm volatile("inl %1, %0"
               : "=a"(value)
               : "Nd"(port));
  return value;
}
void outb_w(uint16 port, uint8 value)
{
  outb(port, value);
  io_wait();
}
uint8 inb_w(uint16 port)
{
  uint8 ret = inb(port);
  io_wait();
  return ret;
}
void outw_w(uint16 port, uint16 value)
{
  outw(port, value);
  io_wait();
}
uint16 inw_w(uint16 port)
{
  uint16 ret = inw(port);
  io_wait();
  return ret;
}
void outl_w(uint16 port, uint32 value)
{
  outl(port, value);
  io_wait();
}
uint32 inl_w(uint16 port)
{
  uint32 ret = inl(port);
  io_wait();
  return ret;
}
