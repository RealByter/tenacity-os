#include "isr.h"
#include "io.h"
#include "frame_buffer.h"

#define EXCEPTION_HANDLING_INTERRUPTS 20 

isr_t interrupt_handlers[256];

void register_interrupt_handler(uint8 n, isr_t handler)
{
  interrupt_handlers[n] = handler;
}

void try_pic_acknowledge(unsigned int interrupt)
{
  if (interrupt < PIC1_START_INTERRUPT || interrupt > PIC2_END_INTERRUPT)
  {
    return;
  }

  if (interrupt < PIC2_START_INTERRUPT)
  {
    outb(PIC1_PORT_A, PIC_ACK);
  }
  else
  {
    outb(PIC2_PORT_A, PIC_ACK);
  }
}

void handle_interrupt(cpu_state_t* context)
{
  try_pic_acknowledge(context->vector_number); 

  if(context->vector_number < EXCEPTION_HANDLING_INTERRUPTS)
  {
    switch(context->vector_number)
    {
      case 0: printf("Divide by 0"); break;
      case 1: printf("Debug Exception"); break;
      case 2: printf("Non-Maskable Intrrupt"); break;
      case 3: printf("Breakpoint"); break;
      case 4: printf("Arithmic Overflow"); break;
      case 5: printf("Bound Range Exceeded"); break;
      case 6: printf("Invalid Opcode"); break;
      case 7: printf("Device Not Available"); break;
      case 8: printf("Double Fault"); break;
      case 9: printf("Coprocessor Segment Overrun"); break;
      case 10: printf("Invalid TSS"); break;
      case 11: printf("Segment Not Present"); break;
      case 12: printf("Stack-Segment Fault"); break;
      case 13: printf("General Protection Fault"); break;
      case 14: printf("Page Fault"); break;
      case 17: printf("Alignment Check"); break;
      case 18: printf("Machine Check"); break;
      case 19: printf("SIMD Floating-Point Exception"); break;
      default: printf("Should've been a reserved and unused interrupt");
    }

    while(1);
  }

  if (interrupt_handlers[context->vector_number] != 0)
  {
    isr_t handler = interrupt_handlers[context->vector_number];
    handler(context);
  }
}