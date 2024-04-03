#include "vmm.h"
#include "string.h"
#include "frame_buffer.h"
#include "isr.h"
#include "ioapic.h"
#include "lapic.h"
#include "frame_buffer.h"
#include "hhdm.h"
#include "heap.h"
#include "scheduler.h"
#include "spinlock.h"
#include "user_interface.h"

page_directory_t **current_directories = NULL;
physical_addr current_pdbr = 0;
const page_directory_t *recursive_directory = 0xFFFFF000;
uint8 ap_activated = 0;

uint32 page_fault_handler(registers_t *r)
{
  // printf_acquire_lock();
  // printf("err_code: %x at: %x in: %d\n", r->err_code, r->eip, get_core_id());
  virtual_addr fault_addr = 0;
  asm volatile("mov %%cr2, %0" : "=r"(fault_addr));
  uint32 pt_index = PAGE_DIRECTORY_INDEX(fault_addr);
  pde *page_directory_entry = 0xFFFFF000 + pt_index * sizeof(uint32);
  pte *page_table_entry = 0xFFC00000 + PAGE_TABLE_INDEX(fault_addr) * sizeof(uint32);
  // printf("fault addr: %x, phys: %x\n", fault_addr, vmm_virtual_to_physical(fault_addr));
  // printf("pte: %x, pde: %x\n", *page_table_entry, *page_directory_entry);
  // printf_release_lock();

  if (!r->err_code || r->err_code == 2 || r->err_code == 4 || r->err_code == 6) // read/write to non-present page
  {
    // printf("allocating a page in page fault handler for %x\n", fault_addr);
    physical_addr page_block = pmm_alloc_block();
    if (!page_block)
    {
      printf("Unable to allocate block for page frame in page fault handler\n");
      while (1)
        ;
    }
    vmm_map_page(page_block, fault_addr);
    asm volatile("jmp ending");
    asm volatile("ending:");
  }
  else
  {
    printf("Page Fault ocurred with error code: %d\n", r->err_code);
    while (1)
      ;
  }
}

pde *vmm_pde_lookup(virtual_addr addr)
{
  return &(recursive_directory->entries[PAGE_DIRECTORY_INDEX(addr)]);
}

uint8 vmm_scheduler_switch_page_directory(physical_addr directory)
{
  if (!directory)
  {
    return 0;
  }
  if (current_directories[get_core_id()] != NULL)
  {
    page_directory_t *virtual = hhdm_assign_page(directory);
    memcpy(&virtual->entries[512], &recursive_directory->entries[512], sizeof(page_directory_t) / 2); // copy the kernel mappings
    virtual->entries[1023] = directory | 0x3;
    hhdm_unassign_page(virtual);
  }

  current_directories[get_core_id()] = directory;
  pmm_load_PDBR(directory);
  return 1;
}

uint8 vmm_switch_page_directory(physical_addr directory)
{
  if (!directory)
  {
    return 0;
  }

  if (current_directories[get_core_id()] != NULL)
  {
    hhdm_acquire_lock();
    page_directory_t *virtual = hhdm_assign_page(directory);
    memcpy(&virtual->entries[512], &recursive_directory->entries[512], sizeof(page_directory_t) / 2); // copy the kernel mappings
    virtual->entries[1023] = directory | 0x3;
    hhdm_unassign_page(virtual);
    hhdm_release_lock();
  }

  current_directories[get_core_id()] = directory;
  pmm_load_PDBR(directory);
  return 1;
}

void vmm_flush_tlb_entry(virtual_addr addr)
{
  asm volatile(
      "invlpg %[addr]"
      :
      : [addr] "m"(addr));
}

void vmm_send_mapping_package(virtual_addr virt, uint32 *addr, uint32 entry)
{
  uint32 cores_num = lapic_get_cores_num();
  uint32 core_id = get_core_id();
  heap_acquire_lock();
  for (uint32 i = 0; i < cores_num; i++)
  {
    if (i != core_id && lapic_get_ap_state(i))
    {
      heap_acquire_lock();
      IPI_map_page *package = malloc(sizeof(IPI_map_page));
      heap_release_lock();
      package->addr = addr;
      package->entry = entry;
      package->virt = virt;
      acquire_spinlock(&(ipi_buffer[i].pending));
      ipi_buffer[i].type = IPI_MAP_PAGE;
      ipi_buffer[i].data = package;
      lapic_send_ipi(i);
    }
  }
  heap_release_lock();
}

void vmm_map_page_with_flags(void *physical, void *virtual, uint32 pde_flags, uint32 pte_flags)
{
  pde *entry = vmm_pde_lookup(virtual);
  // printf("running from: %d\n", get_core_id());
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
    else if (ap_activated)
    {
      // vmm_send_mapping_package(0, page_directory_entry, *page_directory_entry);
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
  else if (ap_activated)
  {
    // vmm_send_mapping_package(virtual, page, *page);
  }

  vmm_flush_tlb_entry(virtual);
}

void vmm_map_page(void *physical, void *virtual)
{
  vmm_map_page_with_flags(physical, virtual, PDE_PRESENT | PDE_WRITABLE, PTE_PRESENT | PTE_WRITABLE);
}

void vmm_unmap_page(void *virtual)
{
  pde *entry = vmm_pde_lookup(virtual);

  if (*entry & PDE_PRESENT)
  {
    uint32 pt_index = PAGE_DIRECTORY_INDEX((uint32) virtual);
    virtual_addr table_virt = 0xFFC00000 + pt_index * PAGE_SIZE;

    uint32 pte_index = PAGE_TABLE_INDEX((uint32) virtual);
    pte *page = table_virt + pte_index * sizeof(uint32);

    *page = 0;
    // vmm_send_mapping_package(virtual, page, *page);
    vmm_flush_tlb_entry(virtual);
    // if(*page & PTE_PRESENT)
    // {
    //   physical_addr block = PAGE_GET_PHYSICAL_ADDRESS(*page);
    //   *page = 0;

    //   vmm_flush_tlb_entry(virtual);
    //   pmm_free_block(block);
    // }

    // TODO: If there isn't any other page in the page table, deallocate it as well
  }
}

void init_vmm(uint32 num_of_cores)
{
  page_table_t *default_page_table = (page_table_t *)pmm_alloc_block();
  if (!default_page_table)
  {
    return;
  }

  page_table_t *kernel_page_table1 = (page_table_t *)pmm_alloc_block();
  if (!kernel_page_table1)
  {
    pmm_free_block(default_page_table);
    return;
  }

  page_table_t *kernel_page_table2 = (page_table_t *)pmm_alloc_block();
  if (!kernel_page_table2)
  {
    pmm_free_block(default_page_table);
    pmm_free_block(kernel_page_table1);
  }

  memset(default_page_table, 0, sizeof(page_table_t));
  memset(kernel_page_table1, 0, sizeof(page_table_t));
  memset(kernel_page_table2, 0, sizeof(page_table_t));

  // identity map first 4mb
  uint32 addr = 0x00000000;
  for (uint32 i = 0; i < PAGES_PER_TABLE; i++, addr += PAGE_SIZE)
  {
    pte page;
    pte_add_attribute(&page, PTE_PRESENT);
    pte_add_attribute(&page, PTE_DONT_UNMAP);
    pte_add_attribute(&page, PTE_WRITABLE);
    pte_set_frame(&page, addr);
    default_page_table->entries[PAGE_TABLE_INDEX(addr)] = page;
  }

  // identity map higher half kernel
  addr = 0x80000000;
  for (uint32 i = 0; i < PAGES_PER_TABLE; i++, addr += PAGE_SIZE)
  {
    pte page;
    memset(&page, 0, sizeof(pte));
    pte_add_attribute(&page, PTE_PRESENT);
    pte_add_attribute(&page, PTE_DONT_UNMAP);
    pte_add_attribute(&page, PTE_WRITABLE);
    pte_set_frame(&page, addr);
    kernel_page_table1->entries[PAGE_TABLE_INDEX(addr)] = page;
  }

  for (uint32 i = 0; i < PAGES_PER_TABLE; i++, addr += PAGE_SIZE)
  {
    pte page;
    memset(&page, 0, sizeof(pte));
    pte_add_attribute(&page, PTE_PRESENT);
    pte_add_attribute(&page, PTE_DONT_UNMAP);
    pte_add_attribute(&page, PTE_WRITABLE);
    pte_set_frame(&page, addr);
    kernel_page_table2->entries[PAGE_TABLE_INDEX(addr)] = page;
  }

  page_directory_t *page_directory = (page_directory_t *)pmm_alloc_block();
  if (!page_directory)
  {
    pmm_free_block(default_page_table);
    pmm_free_block(kernel_page_table1);
    pmm_free_block(kernel_page_table2);
    return;
  }

  memset(page_directory, 0, sizeof(page_directory_t));
  page_directory->entries[1023] = (uint32)page_directory | 0x3; // 0x3 - PRESENT + WRITABLE

  // there is no specific reason as to why the order is reversed
  pde *kernel_entry2 = &(page_directory->entries[PAGE_DIRECTORY_INDEX(0x80400000)]);
  pde_add_attribute(kernel_entry2, PDE_PRESENT);
  pde_add_attribute(kernel_entry2, PDE_WRITABLE);
  pde_add_attribute(kernel_entry2, PDE_DONT_UNMAP);
  pde_set_frame(kernel_entry2, (physical_addr)kernel_page_table2);

  pde *kernel_entry1 = &(page_directory->entries[PAGE_DIRECTORY_INDEX(0x80000000)]);
  pde_add_attribute(kernel_entry1, PDE_PRESENT);
  pde_add_attribute(kernel_entry1, PDE_WRITABLE);
  pde_add_attribute(kernel_entry1, PDE_DONT_UNMAP);
  pde_set_frame(kernel_entry1, (physical_addr)kernel_page_table1);

  pde *default_entry = &(page_directory->entries[PAGE_DIRECTORY_INDEX(0x00000000)]);
  pde_add_attribute(default_entry, PDE_PRESENT);
  pde_add_attribute(default_entry, PDE_PRESENT);
  pde_add_attribute(default_entry, PDE_DONT_UNMAP);
  pde_add_attribute(default_entry, (physical_addr)default_page_table);

  register_interrupt_handler(PAGE_FAULT_VECTOR, page_fault_handler);
  // vmm_switch_page_directory(page_directory);
  pmm_load_PDBR(page_directory);
  pmm_enable_paging();
  heap_acquire_lock();
  current_directories = malloc(sizeof(page_directory_t *) * num_of_cores);
  heap_release_lock();
  current_directories[0] = page_directory;

  init_hhdm(0xFFFFFFFF - 0x80000000, addr); // higher half
  hhdm_deinit_region(0x80000000, addr - 0x80000000);
}

void *vmm_virtual_to_physical(void *virtual)
{
  pde *entry = vmm_pde_lookup(virtual);
  if (*entry == 0)
  {
    return 0;
  }

  pte *page = 0xFFC00000 + PAGE_DIRECTORY_INDEX((uint32) virtual) * PAGE_SIZE + PAGE_TABLE_INDEX((uint32) virtual) * sizeof(uint32);

  if (*page == 0)
  {
    return 0;
  }
  // printf("entry: %x;%x, page_table: %x, page: %x, frame:%x, virt:%x\n", entry, *entry, page_table, page, pte_get_frame(page), ((uint32) virtual & (PAGE_SIZE - 1)));
  return pte_get_frame(*page) + ((uint32) virtual & (PAGE_SIZE - 1));
}

page_directory_t *vmm_create_address_space()
{
  page_directory_t *directory = 0;

  hhdm_acquire_lock();
  directory = (page_directory_t *)hhdm_alloc_page();
  hhdm_release_lock();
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
  return current_directories[get_core_id()];
}

void vmm_copy_kernel(page_directory_t *directory)
{
  memcpy(directory, recursive_directory, sizeof(page_directory_t));
  directory->entries[1023] = (uint32)vmm_virtual_to_physical(directory) | 0x3;
}

void vmm_free_physical_from_directory()
{
  // THIS MIGHT ACCIDENTALLY FREE THE LAPIC/IOAPIC SO IF THERE'S AN ISSUE WITH THEM IT MIGHT BE WITH THIS FUNCTION
  page_directory_t *directory = recursive_directory;
  pde *current_pde = 0;
  pte *current_pte = 0;
  page_table_t *current_table;
  for (uint32 i = 1; i < 512; i++) // only until higher half (0x80000000) + There is something at 0;0 for some reason so we're going to ignore that
  {
    current_pde = 0xFFFFF000 + i * sizeof(uint32);
    if (*current_pde & PDE_PRESENT)
    {
      current_table = 0xFFC00000 + i * PAGE_SIZE;
      for (uint32 j = 0; j < 1024; j++)
      {
        current_pte = (uint32)current_table + j * sizeof(uint32);
        if (*current_pte & PTE_PRESENT && !(*current_pte & PTE_DONT_UNMAP))
        {
          pmm_free_block(PAGE_GET_PHYSICAL_ADDRESS(*current_pte));
        }
        *current_pte = 0;
      }
      if (!(*current_pde & PDE_DONT_UNMAP))
      {
        pmm_free_block(PAGE_GET_PHYSICAL_ADDRESS(*current_pde));
        *current_pde = 0;
      }
    }
  }
}

void vmm_print_current_directory()
{
  vmm_flush_tlb_entry(0xFFFFF000);
  for (uint32 i = 0; i < 1024; i++)
  {
    printf("%x\n", recursive_directory->entries[i]);
  }
}

void init_vmm_for_ap()
{
  page_directory_t *directory = pmm_alloc_block();
  memcpy(directory, current_directories[0], 4096); // copying the main page directory
  directory->entries[1023] = (uint32)directory | 0x3;
  current_directories[get_core_id()] = directory;
  pmm_load_PDBR(directory);
  pmm_enable_paging();
  ap_activated = 1;
}