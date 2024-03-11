#pragma once
#include "types.h"
#include "vmm.h"

void init_hhdm(uint32 size, virtual_addr bitmap);
void hhdm_deinit_region(virtual_addr base, uint32 size);
void *hhdm_alloc_page();
void *hhdm_assign_page(physical_addr block);
void hhdm_free_page(virtual_addr addr);
void *hhdm_unassign_page(virtual_addr addr);
void *hhdm_alloc_pages(uint32 num);
void *hhdm_assign_pages(physical_addr start_block, uint32 num);
void hhdm_free_pages(virtual_addr addr, uint32 num);
void *hhdm_unassign_pages(virtual_addr addr, uint32 num);
void hhdm_map_page(void* physical, void* virtual);
void hhdm_map_page_with_flags(void* physical, void* virtual, uint32 pde_flags, uint32 pte_flags);
uint32 hhdm_test_lock();
void hhdm_acquire_lock();
void hhdm_release_lock();