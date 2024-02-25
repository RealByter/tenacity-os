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

void init_lapic();
void lapic_write_reg(uint32 offset, uint32 value);
uint32 lapic_read_reg(uint32 offset);
void lapic_send_ipi(uint32 dest_id, uint8 vector);
void activate_timer();
void initialize_cores();
void activate_lapic();
void lapic_map_to_virtual(page_directory_t* directory);
