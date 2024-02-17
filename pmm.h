#pragma once
#include "types.h"

typedef uint32 phsyical_addr;

void init_pmm(uint32 size, phsyical_addr bitmap);
void pmm_init_region(phsyical_addr base, uint32 size);
void pmm_deinit_region(phsyical_addr base, uint32 size);
void *pmm_alloc_block();
void pmm_free_block(void *ptr);
void *pmm_alloc_blocks(uint32 num);
void pmm_free_blocks(void *ptr, uint32 num);
void pmm_print_info();
void pmm_load_PDBR(phsyical_addr addr); // PDBR (Page Directory Base Register)
void pmm_enable_paging();