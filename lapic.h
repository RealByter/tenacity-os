#pragma once
#include "types.h"
#include "vmm.h"

#define LAPIC_ID 0x20
#define LAPIC_EOI 0xB0
#define LAPIC_SPURIOUS_VECTOR 0xf0
#define LAPIC_ERROR_STATUS 0x280
#define LAPIC_ICR_LOW 0x300
#define LAPIC_ICR_HIGH 0x310
#define LAPIC_TIMER 0x320
#define LAPIC_LINT0 0x350
#define LAPIC_LINT1 0x360
#define LAPIC_TIMER_INITIAL_COUNT 0x380
#define LAPIC_TIMER_COUNT 0x390
#define LAPIC_TIMER_DIVISOR 0x3e0

typedef enum
{
  IPI_SWITCH_PROCESS,
  IPI_MAP_PAGE,
  IPI_OTHER
} IPI_type;

typedef struct IPI_data
{
  IPI_type type;
  void *data;
  uint32 pending;
} __attribute__((packed)) IPI_data;

extern IPI_data *ipi_buffer;

void lapic_write_reg(uint32 offset, uint32 value);
uint32 lapic_read_reg(uint32 offset);
void lapic_get_base_address();
void lapic_disable_pic();
void lapic_activate_timer();
void lapic_initialize_cores(uint32 num_of_cores);
void activate_lapic();
void lapic_set_ap_as_awaken();
void lapic_map_to_virtual(page_directory_t *directory);
void lapic_send_ipi(sint32 target);
void lapic_setup_ipi(uint32 amount_of_cores);
uint32 lapic_get_cores_num();
uint8 lapic_get_ap_state(uint32 id);
