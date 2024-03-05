#pragma once
#include "types.h"
#include "vmm.h"

void init_hhdm(uint32 size, virtual_addr bitmap);
void hhdm_deinit_region(virtual_addr base, uint32 size);
