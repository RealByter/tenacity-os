#include "timer.h"
#include "isr.h"
#include "scheduler.h"
#include "user_interface.h"

uint32 tick = 0;

static void timer_callback(registers_t* regs)
{
  tick++;
  printf("Tick: %d\n", tick);
}

void init_timer(uint32 freq, void (*function)(void*))
{
  // initialize_idle_process();
  // create_process(function, 0);
  /* Install the function we just wrote */
  register_interrupt_handler(IRQ0, schedule);

  /* Get the PIT value: hardware clock at 1193180 Hz */
  uint32 divisor = 1193180 / freq;
  uint8 low = (uint8)(divisor & 0xFF);
  uint8 high = (uint8)((divisor >> 8) & 0xFF);
  /* Send the command */
  outb(0x43, 0x36); /* Command port */
  outb(0x40, low);
  outb(0x40, high);

  asm volatile("sti");
}