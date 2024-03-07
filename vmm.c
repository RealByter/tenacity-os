#include "vmm.h"
#include "string.h"
#include "frame_buffer.h"
#include "isr.h"
#include "ioapic.h"
#include "lapic.h"
#include "frame_buffer.h"

page_directory_t *current_directory = (void *)0;
pte *temp_pte = NULL;
physical_addr current_pdbr = 0;
const page_directory_t *recursive_directory = 0xFFFFF000;

uint32 page_fault_handler(registers_t *r)
{
  while (1)
    ;
  serial_write(SERIAL_COM1_BASE, "reached", 7);
  virtual_addr fault_addr = 0;
  asm volatile("mov %%cr2, %0" : "=r"(fault_addr));
  printf("err_code: %x\n", r->err_code);
  if (!r->err_code || r->err_code & 2) // read/write to non-present page
  {
    printf("allocating a page in page fault handler for %x\n", fault_addr);
    page_directory_t *page_directory = vmm_get_current_directory();
    physical_addr page_block = pmm_alloc_block();
    if (!page_block)
    {
      printf("Unable to allocate block for page frame in page fault handler\n");
      while (1)
        ;
    }
    vmm_map_page(page_block, fault_addr);
  }
  else
  {
    printf("Page Fault ocurred with error code: %d\n", r->err_code);
    while (1)
      ;
  }
}

uint8 vmm_alloc_page(pte *entry)
{
  void *ptr = pmm_alloc_block();
  if (!ptr)
  {
    return 0;
  }

  pte_set_frame(entry, (physical_addr)ptr);
  pte_add_attribute(entry, PTE_PRESENT);

  return 1;
}

void vmm_free_page(pte *entry)
{
  void *ptr = (void *)pte_get_frame(*entry);

  if (ptr)
  {
    pmm_free_block(ptr);
  }

  pte_delete_attribute(entry, PTE_PRESENT);
}

pte *vmm_pte_lookup(page_table_t *page_table, virtual_addr addr)
{
  if (page_table)
  {
    return &(page_table->entries[PAGE_TABLE_INDEX(addr)]);
  }
  return 0;
}

pde *vmm_pde_lookup(virtual_addr addr)
{
  return &(recursive_directory->entries[PAGE_DIRECTORY_INDEX(addr)]);
}

uint8 vmm_switch_page_directory(physical_addr directory)
{
  if (!directory)
  {
    return 0;
  }

  page_directory_t* virtual = 0x30000000;
  vmm_map_page(directory, virtual);
  memcpy(&virtual->entries[512], &recursive_directory->entries[512], sizeof(page_directory_t) / 2); // copy the kernel mappings
  
  current_directory = directory;
  pmm_load_PDBR(directory);
  return 1;
}

void vmm_flush_tlb_entry(virtual_addr addr)
{
  asm volatile(
      "cli\n\t"
      "invlpg %[addr]\n\t"
      "sti\n\t"
      :
      : [addr] "m"(addr));
}

void vmm_map_page_with_flags(void *physical, void *virtual, uint32 pde_flags, uint32 pte_flags)
{
  pde *entry = vmm_pde_lookup(virtual);

  uint32 pt_index = PAGE_DIRECTORY_INDEX((uint32) virtual);

  // 0xFFC00000 is basically accessing the PTE's. By using the index and multiplying it by the size of a page we get the PTE of the table which is mapped to the physical address of it
  virtual_addr table_virt = 0xFFC00000 + pt_index * PAGE_SIZE;

  if ((*entry & PTE_PRESENT) != PTE_PRESENT)
  {
    physical_addr table_phys = (physical_addr)pmm_alloc_block();
    if (!table_phys)
    {
      return;
    }

    // 0xFFFFF000 is basically accessing the PDE's. By using the index (and multiplying by the size of uint32 since each PDE is a uint32) we get the specific pde
    pde *page_directory_entry = 0xFFFFF000 + pt_index * sizeof(uint32);
    *page_directory_entry = table_phys | pde_flags;

    if ((uint32) virtual < 0x80000000) // the kernel is higher half so below it is the user
    {
      *page_directory_entry |= PDE_USER;
    }

    memset(table_virt, 0, sizeof(page_table_t));
  }
  // I could also do it using the page_table_t but since I didn't use the page_directory_t I wanted to keep it the same. This is just accessing the PTE for the virtual address
  uint32 pte_index = PAGE_TABLE_INDEX((uint32) virtual);
  pte *page = table_virt + pte_index * sizeof(uint32);

  *page = (uint32)physical | pte_flags;
  if ((uint32) virtual < 0x80000000) // the kernel is higher half so below it is the user
  {
    *page |= PTE_USER;
  }

  vmm_flush_tlb_entry(virtual);
}

void vmm_map_page(void *physical, void *virtual)
{
  vmm_map_page_with_flags(physical, virtual, PDE_PRESENT | PDE_WRITABLE, PTE_PRESENT | PTE_WRITABLE);
}

void vmm_unmap_page(void* virtual)
{
  pde *entry = vmm_pde_lookup(virtual);

  if(*entry & PDE_PRESENT)
  {
    uint32 pt_index = PAGE_DIRECTORY_INDEX((uint32)virtual);
    virtual_addr table_virt = 0xFFC00000 + pt_index * PAGE_SIZE;

    uint32 pte_index = PAGE_TABLE_INDEX((uint32)virtual);
    pte* page = table_virt + pte_index * sizeof(uint32);

    if(*page & PTE_PRESENT)
    {
      physical_addr block = PAGE_GET_PHYSICAL_ADDRESS(*page);
      *page = 0;

      vmm_flush_tlb_entry(virtual);
      pmm_free_block(block);
    }

    // TODO: If there isn't any other page in the page table, deallocate it as well
  }
}

void init_vmm()
{
  page_table_t *default_page_table = (page_table_t *)pmm_alloc_block();
  if (!default_page_table)
  {
    return;
  }

  page_table_t *kernel_page_table = (page_table_t *)pmm_alloc_block();
  if (!kernel_page_table)
  {
    pmm_free_block(default_page_table);
    return;
  }

  memset(default_page_table, 0, sizeof(page_table_t));
  memset(kernel_page_table, 0, sizeof(page_table_t));

  // identity map first 4mb
  for (uint32 i = 0, frame = 0x00000000, virtual = 0x00000000; i < PAGES_PER_TABLE; i++, frame += PAGE_SIZE, virtual += PAGE_SIZE)
  {
    pte page;
    pte_add_attribute(&page, PTE_PRESENT);
    pte_add_attribute(&page, PTE_DONT_UNMAP);
    pte_set_frame(&page, frame);
    default_page_table->entries[PAGE_TABLE_INDEX(virtual)] = page;
  }

  // identity map higher half kernel
  for (uint32 i = 0, frame = 0x80000000, virtual = 0x80000000; i < PAGES_PER_TABLE; i++, frame += PAGE_SIZE, virtual += PAGE_SIZE)
  {
    pte page;
    memset(&page, 0, sizeof(pte));
    pte_add_attribute(&page, PTE_PRESENT);
    pte_add_attribute(&page, PTE_DONT_UNMAP);
    pte_set_frame(&page, frame);
    kernel_page_table->entries[PAGE_TABLE_INDEX(virtual)] = page;
  }

  page_directory_t *page_directory = (page_directory_t *)pmm_alloc_block();
  if (!page_directory)
  {
    pmm_free_block(default_page_table);
    pmm_free_block(kernel_page_table);
    return;
  }

  memset(page_directory, 0, sizeof(page_directory_t));
  page_directory->entries[1023] = (uint32)page_directory | 0x3; // 0x3 - PRESENT + WRITABLE

  pde *kernel_entry = &(page_directory->entries[PAGE_DIRECTORY_INDEX(0x80000000)]);
  pde_add_attribute(kernel_entry, PDE_PRESENT);
  pde_add_attribute(kernel_entry, PDE_WRITABLE);
  pde_add_attribute(kernel_entry, PDE_DONT_UNMAP);
  pde_set_frame(kernel_entry, (physical_addr)kernel_page_table);

  // pde *temp_entry = &(page_directory->entries[PAGE_DIRECTORY_INDEX(0xFFFFF000)]);
  // pde_add_attribute(temp_entry, PDE_PRESENT);
  // pde_add_attribute(temp_entry, PDE_WRITABLE);
  // pde_set_frame(temp_entry, (physical_addr)temp_table);

  pde *default_entry = &(page_directory->entries[PAGE_DIRECTORY_INDEX(0x00000000)]);
  pde_add_attribute(default_entry, PDE_PRESENT);
  pde_add_attribute(default_entry, PDE_PRESENT);
  pde_add_attribute(default_entry, PDE_DONT_UNMAP);
  pde_add_attribute(default_entry, (physical_addr)default_page_table);

  register_interrupt_handler(PAGE_FAULT_VECTOR, page_fault_handler);
  current_pdbr = (physical_addr) & (page_directory->entries);
  vmm_switch_page_directory(page_directory);
  pmm_enable_paging();

  // NO IDEA WHY BUT IF I DON'T TO THESE, THE OS CRASHES
  // printf(" ");
  // fb_delete_char();

  // pte framebuffer_page;
  // pte_set_frame(&framebuffer_page, 0xb8000);
  // default_page_table->entries[184] = framebuffer_page;

  // pte fb_check = default_page_table->entries[184];
}

void *vmm_virtual_to_physical(void *virtual)
{
  pde *entry = vmm_pde_lookup(virtual);
  if (*entry == 0)
  {
    return 0;
  }

  pte* page = 0xFFC00000 + PAGE_DIRECTORY_INDEX((uint32)virtual) * PAGE_SIZE + PAGE_TABLE_INDEX((uint32)virtual) * sizeof(uint32);

  if (*page == 0)
  {
    return 0;
  }
  // printf("entry: %x;%x, page_table: %x, page: %x, frame:%x, virt:%x\n", entry, *entry, page_table, page, pte_get_frame(page), ((uint32) virtual & (PAGE_SIZE - 1)));
  return pte_get_frame(*page) + ((uint32) virtual & (PAGE_SIZE - 1));
}

uint8 vmm_create_page_table(page_directory_t *directory, virtual_addr virtual, uint32 flags)
{
  pde *page_directory = directory->entries;
  if (page_directory[PAGE_DIRECTORY_INDEX(virtual)] == 0)
  {
    void *block = pmm_alloc_block();
    if (!block)
    {
      printf("Couldn't allocate a block in vmm_create_page_table\n");
      return 1;
    }
    page_directory[PAGE_DIRECTORY_INDEX(virtual)] = ((uint32)block) | flags;
    memset((uint32 *)page_directory[PAGE_DIRECTORY_INDEX(virtual)], 0, PAGE_SIZE);
    vmm_map_physical_address(directory, block, block, flags);
  }
}

void vmm_map_physical_address(page_directory_t *directory, virtual_addr virtual, physical_addr physical, uint32 flags)
{
  pde *page_directory = directory->entries;
  if (page_directory[PAGE_DIRECTORY_INDEX(virtual)] == 0)
  {
    vmm_create_page_table(directory, virtual, flags);
  }
  ((uint32 *)(page_directory[PAGE_DIRECTORY_INDEX(22)] & ~0xfff))[PAGE_TABLE_INDEX(virtual)] = physical | flags;
}

void *vmm_get_physical_address(page_directory_t *directory, virtual_addr virtual)
{
  pde *page_directory = directory->entries;
  if (page_directory[PAGE_DIRECTORY_INDEX(virtual)] == 0)
  {
    return 0;
  }
  else
  {
    return (void *)((uint32 *)(page_directory[PAGE_DIRECTORY_INDEX(virtual)] & ~0xfff))[PAGE_TABLE_INDEX(virtual)];
  }
}

page_directory_t *vmm_create_address_space()
{
  page_directory_t *directory = 0;

  directory = (page_directory_t *)pmm_alloc_block();
  if (!directory)
  {
    printf("Couldn't allocate a block for create_address_space\n");
    return 0;
  }
  else
  {
    vmm_map_page(directory, 0x2000000);
    directory = 0x2000000;
    memset(directory, 0, sizeof(page_directory_t));
    return directory;
  }
}

page_directory_t *vmm_get_current_directory()
{
  return current_directory;
}

void vmm_copy_kernel(page_directory_t *directory)
{
  memcpy(directory, recursive_directory, sizeof(page_directory_t));
  directory->entries[1023] = (uint32)vmm_virtual_to_physical(directory) | 0x3;
}

void vmm_unmap_page_table(page_directory_t *directory, uint32 virt)
{
  pde *pagedir = directory->entries;
  if (pagedir[virt >> 22] != 0)
  {

    /* get mapped frame */
    void *frame = (void *)(pagedir[virt >> 22] & 0x7FFFF000);

    /* unmap frame */
    // pmm_free_block(frame);
    pagedir[virt >> 22] = 0;
  }
}

void vmm_unmap_physical_address(page_directory_t *directory, uint32 virt)
{
  pde *pagedir = directory->entries;
  if (pagedir[virt >> 22] != 0)
    vmm_unmap_page_table(directory, virt);
}

void vmm_free_physical_from_directory(page_directory_t *directory)
{
  page_table_t *current_table;
  for (uint32 i = 1; i < 1024; i++) // only until higher half (0x80000000) + There is something at 0;0 for some reason so we're going to ignore that
  {
    if (directory->entries[i] & PDE_PRESENT)
    {
      current_table = PAGE_GET_PHYSICAL_ADDRESS(directory->entries[i]);
      for (uint32 j = 0; i < 1024; i++)
      {
        if (current_table->entries[j] & PTE_PRESENT && !(current_table->entries[j] & PTE_DONT_UNMAP))
        {
          printf("freed pte: %d, %d, %x, %x, %x\n", i, j, current_table->entries[j], PAGE_GET_PHYSICAL_ADDRESS(current_table->entries[j]), current_table->entries[j] & PTE_DONT_UNMAP);
          pmm_free_block(PAGE_GET_PHYSICAL_ADDRESS(current_table->entries[j]));
        }
        current_table->entries[j] = 0;
      }
      if (!(directory->entries[i] & PDE_DONT_UNMAP))
      {
        printf("freed pde\n");
        pmm_free_block(PAGE_GET_PHYSICAL_ADDRESS(directory->entries[i]));
        directory->entries[i] = 0;
      }
    }
  }
}

void vmm_print_current_directory()
{
  vmm_flush_tlb_entry(0xFFFFF000);
  for(uint32 i = 0; i < 1024; i++)
  {
    printf("%x\n", recursive_directory->entries[i]);
  }
  // printf("\n");
}