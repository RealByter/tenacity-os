#pragma once
#include "types.h"

void io_wait();
void outb(uint16 port, uint8 value);
uint8 inb(uint16 port);
void outw(uint16 port, uint16 value);
uint16 inw(uint16 port);
void outl(uint16 port, uint32 value);
uint32 inl(uint16 port);
void outb_w(uint16 port, uint8 value);
uint8 inb_w(uint16 port);
void outw_w(uint16 port, uint16 value);
uint16 inw_w(uint16 port);
void outl_w(uint16 port, uint32 value);
uint32 inl_w(uint16 port);
