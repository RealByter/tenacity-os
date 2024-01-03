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
  // printf("tick: %d\n", ++ticks);
  // ticks++;
  // printf("ticks: %d", ticks);
}

void activate_timer()
{
  register_interrupt_handler(IRQ0, timer);
  // Configure timer register
  uint32 timer_register = 32; // vector number
  timer_register |= 0x20000;  // periodic timer
  lapic_write_reg(LAPIC_TIMER, timer_register);

  // Configure divisor
  uint32 divisor = lapic_read_reg(LAPIC_TIMER_DIVISOR);
  divisor = (divisor & 0xFFFFFFF0) | 0x00000008;
  lapic_write_reg(LAPIC_TIMER_DIVISOR, divisor);

  // Set the initial count
  lapic_write_reg(LAPIC_TIMER_INITIAL_COUNT, 32768);

  asm volatile("sti");
}

void wait_ticks(uint32 amount)
{
  uint32 starting_tick = ticks;
  // while (starting_tick + amount > ticks)
  // {
  //   printf("waiting");
  // }
}

void initialize_cores()
{
  // printf("%d", (0xfff00000) | 0x00C500);
  // lapic_write_reg(LAPIC_ICR_LOW, 0xC4500);
  // wait_ticks(1);
  // lapic_write_reg(LAPIC_ICR_LOW, 0xC0500);
  // wait_ticks(2);
  // lapic_write_reg(LAPIC_ERROR_STATUS, 0);
  // lapic_write_reg(LAPIC_ICR_LOW, 0xC4608);
  // wait_ticks(2);
  // lapic_write_reg(LAPIC_ERROR_STATUS, 0);
  // lapic_write_reg(LAPIC_ICR_LOW, 0xC4600);
  // wait_ticks(2);
  uint32 i = 1;
  *((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x280)) = 0;
  // *((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x310)) = (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x310)) & 0x00ffffff) | (i << 24);
  // *((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x310)) = (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x310)) & 0x00ffffff) | (i << 24); // select AP
  *((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) = (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) & 0xfff00000) | 0x0C4500;
  printf("here1");
  do
  {
    __asm__ __volatile__("pause" : : : "memory");
  } while (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) & (1 << 12));
  // *((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x310)) = (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x310)) & 0x00ffffff) | (i << 24); // select AP
  printf("here2");
  *((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) = (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) & 0xfff00000) | 0x0C0500;
  do
  {
    __asm__ __volatile__("pause" : : : "memory");
  } while (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) & (1 << 12)); // wait for delivery
  printf("here3");printf("here3");printf("here3");
  // wait_ticks(10);
  for (int i = 0; i < 2147000000; i++) // until the timer is figured out, this is a bit too much but it works
  {
    
  } // wait 10 msec
  printf("here3");
  // send STARTUP IPI (twice)
  for (uint32 j = 0; j < 2; j++)
  {
    *((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x280)) = 0; // clear APIC errors
    // *((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x310)) = (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x310)) & 0x00ffffff) | (i << 24); // select AP
    *((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) = (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) & 0xfff00000) | 0x0C4608; // trigger STARTUP IPI for 0800:0000
    printf("here4%d", j);
    // wait_ticks(2);                                                                                                          // wait 200 usec
    for (int i = 0; i < 2147000000; i++) // until the timer is figured out, this is a bit too much but it works
    {
     
    }
    do
    {
      __asm__ __volatile__("pause" : : : "memory");
    } while (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) & (1 << 12)); // wait for delivery
    printf("here5%d", j);
  }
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
  // initialize_cores();
  // wait_ticks(30);
  // while(1)
  // {
  //   printf("here");
  // }
}