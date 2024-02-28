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

uint32 page_fault_handler(registers_t *r)
{
  serial_write(SERIAL_COM1_BASE, "reached", 7);
  virtual_addr fault_addr = 0;
  asm volatile("mov %%cr2, %0" : "=r"(fault_addr));

  if (!r->err_code || r->err_code & 2) // read/write to non-present page
  {
    printf("allocating a page in page fault handler for %x\n", fault_addr);
    page_directory_t *page_directory = current_directory;
    pde *entry = vmm_pde_lookup(page_directory, fault_addr);

    if (!(*entry & PTE_PRESENT))
    {
      page_table_t *page_table = (page_table_t *)pmm_alloc_block();
      if (!page_table)
      {
        printf("Unable to allocate block for page table in page fault handler\n");
        while (1)
          ;
      }

      physical_addr frame = pmm_alloc_block();
      if (!frame)
      {
        pmm_free_block(page_table);
        printf("Unable to allocate block for page frame in page fault handler\n");
        while (1)
          ;
      }

      memset(page_table, 0, sizeof(page_table_t));

      pde_add_attribute(entry, PDE_PRESENT);
      pde_add_attribute(entry, PDE_WRITABLE);
      pde_set_frame(entry, (physical_addr)page_table);

      pte *page = &(page_table->entries[PAGE_TABLE_INDEX((uint32)fault_addr)]);

      pte_set_frame(page, frame);
      pte_add_attribute(page, PTE_PRESENT);
      pte_add_attribute(page, PTE_WRITABLE); // maybe sometime check the R/W bit and do it accordingly
    }
    else
    {
      page_table_t *page_table = (page_table_t *)PAGE_GET_PHYSICAL_ADDRESS(*entry);
      pte *page = &(page_table->entries[PAGE_TABLE_INDEX((uint32)fault_addr)]);

      if (!(*page & PTE_FRAME) && !(*page & PTE_PRESENT)) // isn't mapped to any address
      {
        physical_addr frame = pmm_alloc_block();
        if (!frame)
        {
          printf("Unable to allocate block for page frame in existing page table in page fault handler\n");
          while (1)
            ;
        }

        pte_set_frame(page, frame);
        pte_add_attribute(page, PTE_PRESENT);
        pte_add_attribute(page, PTE_WRITABLE); // maybe sometime check the R/W bit and do it accordingly
        printf("page: %x\n", page);
      }
      else // is mapped to an address that isn't mapped (in disk)
      {
        // todo: use the swap file
      }
    }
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

pde *vmm_pde_lookup(page_directory_t *page_directory, virtual_addr addr)
{
  if (page_directory)
  {
    return &(page_directory->entries[PAGE_DIRECTORY_INDEX(addr)]);
  }
  return 0;
}

uint8 vmm_switch_page_directory(page_directory_t *directory)
{
  if (!directory)
  {
    return 0;
  }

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

void vmm_map_page(page_directory_t *page_directory, void *physical, void *virtual)
{
  pde *entry = vmm_pde_lookup(page_directory, virtual);
  // printf("entry: %x\n", entry);
  serial_write(SERIAL_COM1_BASE, "exists", 6);
  if ((*entry & PTE_PRESENT) != PTE_PRESENT)
  {
    physical_addr table_phys = (physical_addr)pmm_alloc_block();
    virtual_addr table_virt = 0xFFFFF000;
    if (!table_phys)
    {
      return;
    }

    // printf("temp_pte:%x\n", *temp_pte);
    printf("table_phys:%x\n", table_phys);
    pte_set_frame(temp_pte, table_phys);
    pte_add_attribute(temp_pte, PTE_PRESENT);
    pte_add_attribute(temp_pte, PTE_WRITABLE);
    // printf("temp_pte: %x\n", *temp_pte);
    memset(table_virt, 0, sizeof(page_table_t));

    pde_add_attribute(entry, PDE_PRESENT);
    pde_add_attribute(entry, PDE_WRITABLE);
    if ((uint32) virtual < 0x80000000) // the kernel is higher half so below it is the user
    {
      pde_add_attribute(entry, PDE_USER);
    }
    pde_set_frame(entry, (physical_addr)table_phys);
  }

  printf("entry: %x\n", *entry);
  // printf("page_get_physical_address: %x\n", PAGE_GET_PHYSICAL_ADDRESS(*entry));
  page_table_t *page_table = (page_table_t *)PAGE_GET_PHYSICAL_ADDRESS(*entry);
  // printf("page_table_addr: %x\n", page_table->entries);
  pte *page_phys = &(page_table->entries[PAGE_TABLE_INDEX((uint32) virtual)]);
  printf("page before: %x:%x\n", page_phys, *page_phys);
  pte_set_frame(temp_pte, page_phys);
  virtual_addr virt_page = 0xFFFFF000 + ((uint32)page_phys & (PAGE_SIZE - 1));
  vmm_flush_tlb_entry(0xFFFFF000);
  memset(virt_page, 0, sizeof(pte));
  printf("page after: %x:%x\n", virt_page, *(uint32 *)virt_page);
  pte_add_attribute(virt_page, PTE_PRESENT);
  pte_add_attribute(virt_page, PTE_WRITABLE);
  if ((uint32) virtual <= 0x80000000) // the kernel is higher half so below it is the user
  {
    pte_add_attribute(virt_page, PTE_USER);
  }
  pte_set_frame(virt_page, (physical_addr)physical);
  pte_delete_attribute(temp_pte, PTE_PRESENT);
  pte_delete_attribute(temp_pte, PTE_WRITABLE);
  vmm_flush_tlb_entry(virtual);
  printf("page addr:%x page: %x\n", virt_page, *(uint32 *)virt_page);
}

void init_vmm()
{
  page_table_t *default_page_table = (page_table_t *)pmm_alloc_block();
  if (!default_page_table)
  {
    return;
  }
  page_table_t *temp_table = (page_table_t *)pmm_alloc_block();
  if (!temp_table)
  {
    pmm_free_block(default_page_table);
    return;
  }

  memset(temp_table, 0, sizeof(page_table_t));

  page_table_t *kernel_page_table = (page_table_t *)pmm_alloc_block();
  if (!kernel_page_table)
  {
    pmm_free_block(default_page_table);
    pmm_free_block(temp_table);
    return;
  }

  memset(default_page_table, 0, sizeof(page_table_t));
  memset(kernel_page_table, 0, sizeof(page_table_t));

  // identity map first 4mb
  for (uint32 i = 0, frame = 0x00000000, virtual = 0x00000000; i < PAGES_PER_TABLE; i++, frame += PAGE_SIZE, virtual += PAGE_SIZE)
  {
    pte page;
    pte_add_attribute(&page, PTE_PRESENT);
    pte_set_frame(&page, frame);
    default_page_table->entries[PAGE_TABLE_INDEX(virtual)] = page;
  }

  temp_pte = &temp_table->entries[PAGE_TABLE_INDEX(0xFFFFF000)];

  // identity map higher half kernel
  for (uint32 i = 0, frame = 0x80000000, virtual = 0x80000000; i < PAGES_PER_TABLE; i++, frame += PAGE_SIZE, virtual += PAGE_SIZE)
  {
    pte page;
    memset(&page, 0, sizeof(pte));
    pte_add_attribute(&page, PTE_PRESENT);
    pte_set_frame(&page, frame);
    kernel_page_table->entries[PAGE_TABLE_INDEX(virtual)] = page;
  }

  page_directory_t *page_directory = (page_directory_t *)pmm_alloc_block();
  if (!page_directory)
  {
    pmm_free_block(default_page_table);
    pmm_free_block(temp_table);
    pmm_free_block(kernel_page_table);
    return;
  }

  memset(page_directory, 0, sizeof(page_directory_t));

  pde *kernel_entry = &(page_directory->entries[PAGE_DIRECTORY_INDEX(0x80000000)]);
  pde_add_attribute(kernel_entry, PDE_PRESENT);
  pde_add_attribute(kernel_entry, PDE_WRITABLE);
  pde_set_frame(kernel_entry, (physical_addr)kernel_page_table);

  pde *temp_entry = &(page_directory->entries[PAGE_DIRECTORY_INDEX(0xFFFFF000)]);
  pde_add_attribute(temp_entry, PDE_PRESENT);
  pde_add_attribute(temp_entry, PDE_WRITABLE);
  pde_set_frame(temp_entry, (physical_addr)temp_table);

  pde *default_entry = &(page_directory->entries[PAGE_DIRECTORY_INDEX(0x00000000)]);
  pde_add_attribute(default_entry, PDE_PRESENT);
  pde_add_attribute(default_entry, PDE_PRESENT);
  pde_add_attribute(default_entry, (physical_addr)default_page_table);

  register_interrupt_handler(PAGE_FAULT_VECTOR, page_fault_handler);
  current_pdbr = (physical_addr) & (page_directory->entries);
  vmm_switch_page_directory(page_directory);
  pmm_enable_paging();

  // NO IDEA WHY BUT IF I DON'T TO THESE, THE OS CRASHES
  printf(" ");
  fb_delete_char();

  pte framebuffer_page;
  pte_set_frame(&framebuffer_page, 0xb8000);
  default_page_table->entries[184] = framebuffer_page;

  pte fb_check = default_page_table->entries[184];
}

void *vmm_virtual_to_physical(page_directory_t *directory, void *virtual)
{
  page_directory_t *page_directory = directory;

  pde *entry = vmm_pde_lookup(page_directory, virtual);
  if (*entry == 0)
  {
    return 0;
  }

  page_table_t *page_table = (page_table_t *)PAGE_GET_PHYSICAL_ADDRESS(*entry);
  pte page = page_table->entries[PAGE_TABLE_INDEX((uint32) virtual)];

  if (page == 0)
  {
    return 0;
  }
  printf("entry: %x;%x, page_table: %x, page: %x, frame:%x, virt:%x\n", entry, *entry, page_table, page, pte_get_frame(page), ((uint32) virtual & (PAGE_SIZE - 1)));
  return pte_get_frame(page) + ((uint32) virtual & (PAGE_SIZE - 1));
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
  // identity map higher half kernel
  // virtual_addr virt = 0x80000000;
  // physical_addr phys = 0x80000000;
  // for (uint32 i = 0; i < PAGES_PER_TABLE; i++)
  // {
  //   vmm_map_page(directory, virt + (i * PAGE_SIZE), phys + (i * PAGE_SIZE));
  // }

  // ioapic_map_to_virtual(directory);
  // lapic_map_to_virtual(directory);
  // fb_map_to_virtual(directory);

  // vmm_map_page(directory, directory, directory);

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
    pte_set_frame(&page, frame);
    default_page_table->entries[PAGE_TABLE_INDEX(virtual)] = page;
  }

  // identity map higher half kernel
  for (uint32 i = 0, frame = 0x80000000, virtual = 0x80000000; i < PAGES_PER_TABLE; i++, frame += PAGE_SIZE, virtual += PAGE_SIZE)
  {
    pte page;
    pte_add_attribute(&page, PTE_PRESENT);
    pte_set_frame(&page, frame);
    kernel_page_table->entries[PAGE_TABLE_INDEX(virtual)] = page;
  }

  // page_directory_t *page_directory = (page_directory_t *)pmm_alloc_block();
  // if (!page_directory)
  // {
  //   pmm_free_block(default_page_table);
  //   pmm_free_block(kernel_page_table);
  //   return;
  // }

  memset(directory, 0, sizeof(page_directory_t));

  pde *kernel_entry = &(directory->entries[PAGE_DIRECTORY_INDEX(0x80000000)]);
  pde_add_attribute(kernel_entry, PDE_PRESENT);
  pde_add_attribute(kernel_entry, PDE_WRITABLE);
  pde_set_frame(kernel_entry, (physical_addr)kernel_page_table);

  pde *default_entry = &(directory->entries[PAGE_DIRECTORY_INDEX(0x00000000)]);
  pde_add_attribute(default_entry, PDE_PRESENT);
  pde_add_attribute(default_entry, PDE_PRESENT);
  pde_add_attribute(default_entry, (physical_addr)default_page_table);

  // register_interrupt_handler(PAGE_FAULT_VECTOR, page_fault_handler);
  // current_pdbr = (physical_addr) & (page_directory->entries);
  // vmm_switch_page_directory(page_directory);
  // pmm_enable_paging();

  // NO IDEA WHY BUT IF I DON'T TO THESE, THE OS CRASHES
  printf(" ");
  fb_delete_char();

  pte framebuffer_page;
  pte_set_frame(&framebuffer_page, 0xb8000);
  default_page_table->entries[184] = framebuffer_page;

  pte fb_check = default_page_table->entries[184];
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
