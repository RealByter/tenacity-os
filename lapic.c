#include "lapic.h"
#include "user_interface.h"

uint32 LAPIC_BASE_ADDRESS = 0;

void lapic_write_reg(uint32 offset, uint32 value)
{
  volatile uint32* lapic_register = (volatile uint32*)(LAPIC_BASE_ADDRESS + offset);
  *lapic_register = value;
}

uint32 lapic_read_reg(uint32 offset)
{
  volatile uint32* lapic_register = (volatile uint32*)(LAPIC_BASE_ADDRESS + offset);
  return *lapic_register;
}

void lapic_send_ipi(uint32 dest_id, uint8 vector)
{
  lapic_write_reg(LAPIC_ICR_HIGH, dest_id << 24);
  lapic_write_reg(LAPIC_ICR_LOW, vector);
}

void init_lapic()
{
  uint32 eax, edx;
  uint32 ecx = 0x1B;
  asm volatile("rdmsr" : "=a" (eax), "=d" (edx) : "c" (ecx));

  LAPIC_BASE_ADDRESS = (eax >> 12);
  uint32 lapic_id = lapic_read_reg(LAPIC_ID);
  printf("%d\n", lapic_id);

  uint32 bsp_flag = (eax >> 8) & 0x01;
  printf("%d\n", bsp_flag);
}