#include "isr.h"
#include "io.h"
#include "frame_buffer.h"

isr_t interrupt_handlers[256];

void register_interrupt_handler(uint8 n, isr_t handler)
{
  interrupt_handlers[n] = handler;
}

void pic_acknowledge(unsigned int interrupt)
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
  pic_acknowledge(context->vector_number); 
  char printed_vector[1];
  printed_vector[0] = context->vector_number + 33;

  if (interrupt_handlers[context->vector_number] != 0)
  {
    isr_t handler = interrupt_handlers[context->vector_number];
    handler(context);
  }
}