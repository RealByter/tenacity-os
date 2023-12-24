#include "paging.h"

// Global variable to store the currently active page table
PageTable* current_page_table;

PageTable* initialize_page_table(void) {
    // Allocate memory for the page table
    PageTable* new_page_table = (PageTable*)malloc(sizeof(PageTable));

    // Initialize page table entries (you may want to customize this based on your needs)
    for (int i = 0; i < 1024; ++i) {
        new_page_table->entries[i].present = 0;
        new_page_table->entries[i].read_write = 1;  // Read-write enabled
        // Initialize other flags and frame addresses as needed...
        new_page_table->entries[i].frame = 0;
    }

    return new_page_table;
}

void switch_page_table(PageTable* new_page_table) {
    // Update the global variable to point to the new page table
    current_page_table = new_page_table;

    // Load the new page table into the CR3 register
    asm volatile("mov %0, %%cr3" : : "r" ((uint32)(new_page_table)));
}