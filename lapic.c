#include "lapic.h"
#include "user_interface.h"
#include "serial_port.h"
#include "isr.h"

uint32 LAPIC_BASE_ADDRESS = 0;
extern uint32 LAPIC_BASE_ADDRESS;

// ----------------------------------------------------------------
// Disabling PIC
#define PIC_COMMAND_MASTER 0x20
#define PIC_COMMAND_SLAVE 0xa0
#define PIC_DATA_MASTER 0x21
#define PIC_DATA_SLAVE 0xa1

#define PIC_ICW_1 0x11
#define PIC_ICW_2_M 0x20
#define PIC_ICW_2_S 0x28
#define PIC_ICW_3_M 0x2
#define PIC_ICW_3_S 0x4
#define PIC_ICW_4 0x01

void disable_pic()
{
  outb(PIC_COMMAND_MASTER, PIC_ICW_1);
  outb(PIC_COMMAND_SLAVE, PIC_ICW_1);
  outb(PIC_DATA_MASTER, PIC_ICW_2_M);
  outb(PIC_DATA_SLAVE, PIC_ICW_2_S);
  outb(PIC_DATA_MASTER, PIC_ICW_3_M);
  outb(PIC_DATA_SLAVE, PIC_ICW_3_S);
  outb(PIC_DATA_MASTER, PIC_ICW_4);
  outb(PIC_DATA_SLAVE, PIC_ICW_4);
  outb(PIC_DATA_MASTER, 0xFF);
  outb(PIC_DATA_SLAVE, 0xFF);
}
//----------------------------------------------------------------

void lapic_write_reg(uint32 offset, uint32 value)
{
  volatile uint32 *lapic_register = (volatile uint32 *)(LAPIC_BASE_ADDRESS + offset);
  *lapic_register = value;
}

uint32 lapic_read_reg(uint32 offset)
{
  volatile uint32 *lapic_register = (volatile uint32 *)(LAPIC_BASE_ADDRESS + offset);
  return *lapic_register;
}

void lapic_send_ipi(uint32 dest_id, uint8 vector)
{
  lapic_write_reg(LAPIC_ICR_HIGH, dest_id << 24);
  lapic_write_reg(LAPIC_ICR_LOW, vector);
}

void get_base_address()
{
  uint32 eax, edx;
  uint32 ecx = 0x1B;
  asm volatile("rdmsr" : "=a"(eax), "=d"(edx) : "c"(ecx));
  LAPIC_BASE_ADDRESS = eax & 0xfffff000; // for some reason it doesn't read the last 0x00
}

void activate_lapic()
{
  lapic_write_reg(LAPIC_ERROR_STATUS, 0);
  uint32 spurious_vector = lapic_read_reg(LAPIC_SPURIOUS_VECTOR);
  spurious_vector |= 0x000001FF; // set the enable lapic flag and set the vector number for the spurious vector to be 255
  lapic_write_reg(LAPIC_SPURIOUS_VECTOR, spurious_vector);
}

uint32 ticks = 0;
void timer()
{
  printf("tick: %d\n", ++ticks);
}

void activate_timer()
{
  register_interrupt_handler(IRQ0, timer);
  // Configure timer register 
  uint32 timer_register = 32; // vector number
  timer_register |= 0x20000; // periodic timer
  lapic_write_reg(LAPIC_TIMER, timer_register);

  // Configure divisor
  uint32 divisor = lapic_read_reg(LAPIC_TIMER_DIVISOR);
  divisor = (divisor & 0xFFFFFFF0) | 0x00000008;
  lapic_write_reg(LAPIC_TIMER_DIVISOR, divisor);

  // Set the initial count
  lapic_write_reg(LAPIC_TIMER_INITIAL_COUNT, 32768);

  asm volatile("sti");
}

void init_lapic()
{

  // uint32 lapic_id = lapic_read_reg(LAPIC_ID);
  // printf("%d\n", lapic_id);

  // uint32 bsp_flag = (eax >> 8) & 0x01;
  // printf("%d\n", bsp_flag);
  get_base_address();
  disable_pic();
  activate_lapic();
  activate_timer();
}