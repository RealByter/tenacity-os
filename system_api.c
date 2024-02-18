#include "system_api.h"
#include "isr.h"
#include "user_interface.h"

uint32 service_dispatcher(registers_t* r)
{
  printf("here");
}

void init_system_api()
{
  register_interrupt_handler(0x80, service_dispatcher);
}