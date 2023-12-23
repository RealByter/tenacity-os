#ifndef INCLUDE_PAGING_H
#define INCLUDE_PAGING_H

#pragma once
#include "types.h"
#include "heap.h"

// Constants for page sizes
#define PAGE_SIZE 4096  // 4 KB page size (common on x86 architecture)

// Structure for a page table entry
typedef struct {
    uint32 present : 1;   // Page present in memory
    uint32 read_write : 1; // Read-only if clear, readwrite if set
    // Other flags...

    uint32 frame : 20;     // Frame address (physical address of the page)
} PageTableEntry;

// Structure for a page table
typedef struct {
    PageTableEntry entries[1024]; // single-level page table
} PageTable;

// Function prototypes
PageTable* initialize_page_table();
void switch_page_table(PageTable* new_page_table);

#endif /* INCLUDE_PAGING_H */