#include "types.h"

typedef uint32 phsyical_addr;

void init_pmm(uint32 size, phsyical_addr bitmap);
void pmm_init_region(phsyical_addr base, uint32 size);
void pmm_deinit_region(phsyical_addr base, uint32 size);
void* pmm_alloc_block();
void pmm_free_block(void* p);