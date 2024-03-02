#include "scheduler.h"
#include "heap.h"
#include "isr.h"
#include "idt.h"
#include "paging.h"
#include "lapic.h"
#include "image.h"
#include "vfs.h"
#include "user_interface.h"

thread_control_block_t *current_tasks_TCB[NUM_OF_CORES]; // Each index corresponds to a core id
thread_control_block_t *first_high_priority_task_TCB;
thread_control_block_t *first_low_priority_task_TCB;
// thread_control_block_t **current_low_task_TCB = 0;
// thread_control_block_t **current_high_task_TCB = 0;
thread_control_block_t *terminated_task_list = 0;
IPI_data ipi_buffer[NUM_OF_CORES];
uint8 scheduling_activated = 0;
uint32 id = 0;

process_t process_list[MAX_PROCESSES];
process_t current_process;
/*
TODO:
add counter for amount of tasks in each list (maybe a struct that contains a pointer to the first task and number of tasks) NOT NEEDED
whenever a task is changed to, remove it from the list and add the previous one to the end of the correct list DONE
that means that we need to add a priority field for a task DONE
have a list of pointers to save the current task of each core DONE
maybe have the scheduler make an IPI so that only one core would be responsible on scheduling instead of each core having it's scheduling algorithm run
update the assembly
*/

void task_start_up_function(void (*function)(void), uint32 argc, ...)
{
  uint32 *argv = (uint32 *)&argc + 1;
  for (uint32 i = 0; i < argc; i++)
  {
    asm volatile("push %0" : : "r"(argv[i]));
  }
  function();
  current_tasks_TCB[get_core_id()]->status = DEAD;
  while (1)
    ;
}

uint32 handle_ipi_schedule()
{
  if (ipi_buffer[get_core_id()].type == IPI_SWITCH_TASK)
  {
    ipi_buffer[get_core_id()].done = 1;
    return ipi_buffer[get_core_id()].data;
  }
}

void initialize_multitasking()
{
  if (!scheduling_activated)
  {
    register_interrupt_handler(IRQ2, handle_ipi_schedule);
  }

  thread_control_block_t *main_task_TCB = (thread_control_block_t *)malloc(sizeof(thread_control_block_t));
  current_tasks_TCB[get_core_id()] = main_task_TCB;

  main_task_TCB->kernel_top_stack = NULL;
  main_task_TCB->virtual_address_space = NULL; // irrelavent for now
  main_task_TCB->next_task = NULL;
  main_task_TCB->status = RUNNING;
  main_task_TCB->page_table = initialize_page_table();
  main_task_TCB->id = id++;
  main_task_TCB->priority = LOW_PRIORITY;
  scheduling_activated++;
}

void create_kernel_task(uint8 priority, void (*start_function)(void), uint32 argc, ...)
{
  uint32 *argv = (uint32 *)&argc + 1;
  thread_control_block_t *new_task = (thread_control_block_t *)malloc(sizeof(thread_control_block_t));

  new_task->stack_start = malloc(512);
  new_task->kernel_top_stack = (uint32)((uint8 *)new_task->stack_start + 512);
  new_task->virtual_address_space = NULL; // irrelavent for now
  new_task->status = READY;
  new_task->next_task = NULL;
  new_task->page_table = initialize_page_table();
  new_task->priority = priority;
  new_task->id = id++;

  uint32 *stack_top = (uint32 *)(new_task->kernel_top_stack);
  for (uint32 i = 0; i < argc; i++)
  {
    *(--stack_top) = argv[i];
  }
  *(--stack_top) = argc;
  *(--stack_top) = (uint32)start_function;
  *(--stack_top) = 0; // need to figure out why putting a zero here works (guess: this is where the eip gets pushed)
  registers_t *context = (registers_t *)((uint32)stack_top - sizeof(registers_t));
  context->eip = (uint32)task_start_up_function;
  context->esp = (uint32) & (context->esp);
  context->cs = KERNEL_CS;
  context->eflags = 0x202;
  new_task->kernel_top_stack = (uint32)context;

  // if (!ap_awaken)
  //   return;

  // if(priority == HIGH_PRIORITY)
  // {
  //   push_task(&first_high_priority_task_TCB, new_task);
  // }
  // else
  // {
  //   push_task(&first_low_priority_task_TCB, new_task);
  // }
  // return;

  if (priority == HIGH_PRIORITY)
  {
    if (first_high_priority_task_TCB == NULL)
    {
      // for (uint8 i = BSP_ID; i < NUM_OF_CORES; i++)
      for (uint8 i = BSP_ID; i < 1; i++)
      {
        if (current_tasks_TCB[i]->priority == LOW_PRIORITY)
        {
          if (i == get_core_id())
          {
            push_task(&first_low_priority_task_TCB, current_tasks_TCB[i]);
            ipi_buffer[i].data = (void *)new_task;
            ipi_buffer[i].type = IPI_SWITCH_TASK;
            ipi_buffer[i].done = 0;
            asm volatile("int $34"); // the ipi that changes tasks
          }
          else
          {
            ipi_buffer[i].data = (void *)new_task;
            ipi_buffer[i].type = IPI_SWITCH_TASK;
            ipi_buffer[i].done = 0;

            lapic_write_reg(LAPIC_ICR_HIGH, i << 24);
            lapic_write_reg(LAPIC_ICR_LOW, 0xFF);
            do
            {
              asm volatile("pause" : : : "memory");
            } while (!(ipi_buffer[i].done));
          }
          break;
        }
      }
    }
    push_task(&first_high_priority_task_TCB, new_task);
  }
  else if (priority == LOW_PRIORITY)
  {
    push_task(&first_low_priority_task_TCB, new_task);
  } // there's no other option currently
}

thread_control_block_t *pop_task_from_beginning(thread_control_block_t **head)
{
  if (*head == NULL)
  {
    return current_tasks_TCB[get_core_id()];
  }

  thread_control_block_t *temp = *head;
  *head = temp->next_task;
  temp->next_task = NULL;
  return temp;
}

thread_control_block_t *pop_task_from_end(thread_control_block_t **head)
{
  thread_control_block_t *end = *head;
  thread_control_block_t *prev = NULL;

  while (end->next_task != NULL)
  {
    prev = end;
    end = end->next_task;
  }

  prev->next_task = NULL;
  return end;
}

thread_control_block_t *delete_task(thread_control_block_t **head, thread_control_block_t *task)
{
  if (*head == task)
  {
    return pop_task_from_beginning(head);
  }

  if (task->next_task == NULL)
  {
    return pop_task_from_end(head);
  }

  thread_control_block_t *temp = *head;
  thread_control_block_t *prev = NULL;

  while (temp != NULL && temp != task)
  {
    prev = temp;
    temp = temp->next_task;
  }

  if (temp == NULL)
  {
    return;
  }

  prev->next_task = temp->next_task;
  return temp;
}

void push_task(thread_control_block_t **head, thread_control_block_t *task)
{
  if (*head == NULL)
  {
    *head = task;
    return;
  }

  thread_control_block_t *current = *head;
  while (current->next_task != NULL)
  {
    current = current->next_task;
  }
  current->next_task = task;
}

uint32 ticks = 0;
void wait_ticks(uint32 amount)
{
  uint32 end_tick = ticks + amount;
  uint32 start_tick = ticks;
  while (ticks <= end_tick)
  {
  }
}

uint32 get_core_id()
{
  uint32 core_id;

  asm volatile(
      "mov $1, %%eax\n"
      "cpuid\n"
      "shr $24, %%ebx\n"
      "mov %%ebx, %0\n"
      : "=r"(core_id)
      :
      : "%eax", "%ebx");

  return core_id;
}

thread_control_block_t *process_next_task(uint8 core_id)
{
  thread_control_block_t *current_task = current_tasks_TCB[core_id];
  if (current_task->status == DEAD)
  {
    push_task(&terminated_task_list, current_task);
  }
  else
  {
    current_task->status = READY;
    if (current_task->priority == HIGH_PRIORITY)
    {
      push_task(&first_high_priority_task_TCB, current_task);
    }
    else if (current_task->priority == LOW_PRIORITY)
    {
      push_task(&first_low_priority_task_TCB, current_task);
    } // currently there's no other option
  }

  thread_control_block_t *next_task = NULL;
  if (first_high_priority_task_TCB != NULL)
  {
    next_task = pop_task_from_beginning(&first_high_priority_task_TCB);
  }
  else if (first_low_priority_task_TCB != NULL)
  {
    next_task = pop_task_from_beginning(&first_low_priority_task_TCB);
  } // handle else (idle task)

  return next_task;
}

uint32 schedule()
{
  ticks++;
  if (!scheduling_activated)
    return 0;

  // printf("id:%d;", current_tasks_TCB[BSP_ID]->id);
  // printf("rtasks: ");
  // thread_control_block_t* current_task_to_print = first_high_priority_task_TCB;
  // while (current_task_to_print != NULL)
  // {
  //   printf("%d, ", current_task_to_print->id);
  //   current_task_to_print = current_task_to_print->next_task;
  // }
  // printf("; ");
  // do
  // {
  //   __asm__ __volatile__("pause" : : : "memory");
  // } while (lapic_read_reg(LAPIC_ICR_LOW) & (1 << 12)); // wait for delivery

  // lapic_write_reg(LAPIC_ICR_HIGH, 1 << 24);
  // lapic_write_reg(LAPIC_ICR_LOW, 0x00000022);

  // clean terminated tasks
  thread_control_block_t *temp;

  while (terminated_task_list != NULL)
  {
    temp = terminated_task_list;
    terminated_task_list = terminated_task_list->next_task;
    delete_task(&terminated_task_list, temp);
    free(temp->stack_start);
    free(temp);
  }

  thread_control_block_t *next_BSP_task = process_next_task(BSP_ID);

  if (scheduling_activated != NUM_OF_CORES)
  {
    return next_BSP_task;
  }
  // for(uint8 i = BSP_ID + 1; i < NUM_OF_CORES; i++)
  // {
  //   thread_control_block_t* next_AP_task = process_next_task(i);
  //   ipi_buffer[i].data = (void*)next_AP_task;
  //   ipi_buffer[i].type = IPI_SWITCH_TASK;
  //   ipi_buffer[i].done = 0;

  //   lapic_write_reg(LAPIC_ICR_HIGH, i << 24);
  //   lapic_write_reg(LAPIC_ICR_LOW, 0xFF);
  //   do
  //   {
  //     asm volatile("pause" : : : "memory");
  //   } while(!(ipi_buffer[i].done));
  // }

  return next_BSP_task;
}

void yield(thread_control_block_t *task, uint8 core_id)
{
  const uint8 JUNK_VALUES = 2;
  asm volatile("cli");
  thread_control_block_t *current_task = current_tasks_TCB[core_id];
  if (current_task->status == DEAD)
  {
    push_task(&terminated_task_list, current_task);
  }
  else
  {
    current_task->status = READY;
    if (current_task->priority == HIGH_PRIORITY)
    {
      push_task(&first_high_priority_task_TCB, current_task);
    }
    else if (current_task->priority == LOW_PRIORITY)
    {
      push_task(&first_low_priority_task_TCB, current_task);
    } // currently there's no other option
  }

  asm volatile("pushf");
  asm volatile("push %cs");

  switch_to_task(task);
  asm volatile("sti");
}

uint8 validate_image(void *image)
{

  IMAGE_DOS_HEADER *dosHeader = 0;
  IMAGE_NT_HEADERS *ntHeaders = 0;

  /* validate program file */
  dosHeader = (IMAGE_DOS_HEADER *)image;
  printf("%x\n", dosHeader->e_magic);
  if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE)
  {
    printf("here1\n");
    return 0;
  }
  if (dosHeader->e_lfanew == 0)
  {
    printf("here2\n");
    return 0;
  }

  /* make sure header is valid */
  ntHeaders = (IMAGE_NT_HEADERS *)(dosHeader->e_lfanew + (uint32)image);
  if (ntHeaders->Signature != IMAGE_NT_SIGNATURE)
    return 0;

  /* only supporting for i386 archs */
  if (ntHeaders->FileHeader.Machine != IMAGE_FILE_MACHINE_I386)
    return 0;

  /* only support 32 bit executable images */
  if (!(ntHeaders->FileHeader.Characteristics &
        (IMAGE_FILE_EXECUTABLE_IMAGE | IMAGE_FILE_32BIT_MACHINE)))
  {
    return 0;
  }

  /* only support 32 bit optional header format */
  if (ntHeaders->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC)
    return 0;
  return 1;
}

// // uint8 load_image(char *appname, page_directory_t *space, virtual_addr *image_base, uint32 *image_size, virtual_addr *entry)
// // {

// //   unsigned char buf[512];
// //   IMAGE_DOS_HEADER *dosHeader;
// //   IMAGE_NT_HEADERS *ntHeaders;
// //   sint32 fd;
// //   unsigned int i;
// //   unsigned char *memory;

// //   /* open file */
// //   fd = vfs_open_file(appname, "r");
// //   if (fd == FS_INVALID)
// //     return 0;
// //   if (fd == FS_DIRECTORY)
// //     return 0;

// //   /* read 512 bytes into buffer */
// //   vfs_read_file(fd, buf, 512);
// //   if (!validate_image(buf))
// //   {
// //     volCloseFile(fd);
// //     return 0;
// //   }
// //   dosHeader = (IMAGE_DOS_HEADER *)buf;
// //   ntHeaders = (IMAGE_NT_HEADERS *)(dosHeader->e_lfanew + (uint32_t)buf);

// //   /* allocate frame for the block we are about to read. */
// //   memory = (unsigned char *)pmmngr_alloc_block();

// //   /* copy the 512 bytes we just read and rest of page. */
// //   memcpy(memory, buf, 512);
// //   uint32 bytes_read = 1;
// //   for (i = 1; i <= ntHeaders->OptionalHeader.SizeOfImage / 512; i++)
// //   {
// //     bytes_read = vfs_read_file(fd, memory + 512 * i, 512);
// //     if (bytes_read == 0)
// //       break;
// //   }

// //   /* map first 4k block. */
// //   vmm_map_physical_address(space, ntHeaders->OptionalHeader.ImageBase,
// //                             (uint32_t)memory, PTE_PRESENT | PTE_WRITABLE | PTE_USER);

// //   /* load rest of image */
// //   i = 1;
// //   bytes_read = 1;
// //   while (bytes_read > 0)
// //   {

// //     /* allocate new frame */
// //     unsigned char *cur = (unsigned char *)pmmngr_alloc_block();

// //     /* read block */
// //     int curBlock = 0;
// //     for (curBlock = 0; curBlock < 8; curBlock++)
// //     {
// //       bytes_read = vfs_read_file(fd, cur + 512 * curBlock, 512);
// //       if (bytes_read == 0)
// //         break;
// //     }
// //     /* map page into process address space */
// //     vmm_map_physical_address(space, ntHeaders->OptionalHeader.ImageBase + i * 4096,
// //                              (uint32_t)cur, PTE_PRESENT | PTE_WRITABLE | PTE_USER);
// //     i++;
// //   }

// //   /* output paramaters. */
// //   if (image_base)
// //     *image_base = ntHeaders->OptionalHeader.ImageBase;
// //   if (image_size)
// //     *image_size = ntHeaders->OptionalHeader.SizeOfImage;
// //   if (entry)
// //     *entry = ntHeaders->OptionalHeader.AddressOfEntryPoint;

// //   /* close file. */
// //   vfs_close_file(fd);
// //   return 1;
// // }

// // uint8 create_user_stack(page_directory_t* space) {

// // 	/* this will call our address space allocator
// // 	to reserve area in user space. Until then,
// // 	return error. */

// // 	return 0;
// // }

// // process_t* add_process(process_t p) {
// // 	for (uint32 c = 0; c < MAX_PROCESSES; c++) {
// // 		/* id's of -1 are free. */
// // 		if (process_list[c].id != PROCESS_INVALID_ID) {
// // 			process_list[c] = p;
// // 			return &process_list[c];
// // 		}
// // 	}
// // 	return 0;
// // }

// // uint8 create_process(char *process_name)
// // {
// //   page_directory_t *address_space;
// //   process_t process;
// //   virtual_addr base;
// //   virtual_addr entry;
// //   uint32 size;

// //   address_space = create_address_space();

// //   if(!load_image(process_name, address_space, &base, &size, &entry))
// //   {
// //     return 0;
// //   }

// //   if(!create_user_stack(address_space))
// //   {
// //     return 0;
// //   }

// //   process.image_base = 0;
// //   process.page_directory = address_space;

// //   process.thread_count = 0;

// //   process.threads[0].parent =
// // }

process_t *get_current_process()
{
  return &current_process;
}

// // void mapKernelSpace(page_directory_t *addressSpace)
// // {
// //   uint32_t virtualAddr;
// //   uint32_t physAddr;
// //   /*
// //     default flags. Note USER bit not set to prevent user mode access
// //   */
// //   int flags = PTE_PRESENT | PTE_WRITABLE;
// //   /*
// //     map kernel stack space (at idenitity mapped 0x8000-0x9fff)
// //   */
// //   vmm_map_physical_address(addressSpace, 0x8000, 0x8000, flags);
// //   vmm_map_physical_address(addressSpace, 0x9000, 0x9000, flags);
// //   /*
// //     identity map kernel image (7 pages at 2GB)
// //   */
// //   virtualAddr = 0xb0000000;
// //   physAddr = 0xb0000000;
// //   for (uint32_t i = 0; i < 10; i++)
// //   {
// //     vmm_map_physical_address(addressSpace,
// //                               virtualAddr + (i * PAGE_SIZE),
// //                               physAddr + (i * PAGE_SIZE),
// //                               flags);
// //   }
// //   /*
// //     map display memory for debug minidriver
// //     idenitity mapped 0xa0000-0xBF000.
// //     Note:
// //       A better alternative is to have a driver associated
// //       with the physical memory range map it. This should be automatic;
// //       through an IO manager or driver manager.
// //   */
// //   virtualAddr = 0xa0000;
// //   physAddr = 0xa0000;
// //   for (uint32_t i = 0; i < 31; i++)
// //   {
// //     vmm_map_physical_address(addressSpace,
// //                               virtualAddr + (i * PAGE_SIZE),
// //                               physAddr + (i * PAGE_SIZE),
// //                               flags);
// //   }

// //   /* map page directory itself into its address space */
// //   vmm_map_physical_address(addressSpace, (uint32_t)addressSpace,
// //                             (uint32_t)addressSpace, PTE_PRESENT | PTE_WRITABLE);
// // }

page_directory_t *prev_page_directory = NULL;

uint32 create_process(char *process_name)
{

  IMAGE_DOS_HEADER *dos_header = 0;
  IMAGE_NT_HEADERS *nt_headers = 0;
  sint32 fd;
  page_directory_t *addressSpace = 0;
  process_t *process = 0;
  thread_t *main_thread = 0;
  uint8 *memory = 0;
  uint8 buf[512];
  uint32 i = 0;

  /* open file */
  fd = vfs_open_file(process_name, "r");
  if (fd == FS_INVALID)
  {
    printf("here1\n");
    return 0;
  }
  if (fd == FS_DIRECTORY)
  {
    printf("here2\n");
    return 0;
  }

  /* read 512 bytes into buffer */
  vfs_read_file(fd, buf, 512);
  if (!validate_image(buf))
  {
    vfs_close_file(fd);
    return 0;
  }
  dos_header = (IMAGE_DOS_HEADER *)buf;
  nt_headers = (IMAGE_NT_HEADERS *)(dos_header->e_lfanew + (uint32)buf);
  printf("magic: %x\n", nt_headers->OptionalHeader.SizeOfImage);

  /* get process virtual address space */
  //        addressSpace = vmmngr_createAddressSpace ();
  addressSpace = vmm_create_address_space();
  if (!addressSpace)
  {
    vfs_close_file(fd);
    return 0;
  }
  vmm_copy_kernel(addressSpace);
  // lapic_map_to_virtual(vmm_get_current_directory());
  // ioapic_map_to_virtual(vmm_get_current_directory());
  // fb_map_to_virtual(vmm_get_current_directory());
  /*
    map kernel space into process address space.
    Only needed if creating new address space
  */
  // mapKernelSpace (addressSpace);

  /* create PCB */
  process = get_current_process();
  process->id = 1;
  process->page_directory = addressSpace;
  process->priority = 1;
  process->status = RUNNING;
  process->thread_count = 1;

  /* create thread descriptor */
  main_thread = &process->threads[0];
  main_thread->kernel_stack = 0;
  main_thread->parent = process;
  main_thread->priority = 1;
  main_thread->state = RUNNING;
  main_thread->initial_stack = 0;
  main_thread->stack_limit = (void *)((uint32)main_thread->initial_stack + 4096);
  main_thread->image_base = nt_headers->OptionalHeader.ImageBase;
  main_thread->image_size = nt_headers->OptionalHeader.SizeOfImage;
  memset(&main_thread->frame, 0, sizeof(trap_frame_t));
  main_thread->frame.eip = nt_headers->OptionalHeader.AddressOfEntryPoint + nt_headers->OptionalHeader.ImageBase;
  main_thread->frame.flags = 0x200;
  asm volatile("jmp breakp");
  asm volatile("breakp:");
  // uint32 ptr_before = malloc(32);
  // printf("ptr_before: %x\n", ptr_before);
  // free(ptr_before);
  prev_page_directory = vmm_get_current_directory();
  printf("----------before------------\n");
  heap_print_blocks();
  // vmm_print_current_directory();
  vmm_switch_page_directory(vmm_virtual_to_physical(addressSpace));
  // vmm_print_current_directory();
  printf("-----------after------------\n");
  heap_print_blocks();
  printf("new addr space: %x\n", vmm_virtual_to_physical(addressSpace));
  uint32 ptr = malloc(32);
  printf("ptr: %x\n", ptr);
  /* copy our 512 block read above and rest of 4k block */
  memory = (unsigned char *)pmm_alloc_blocks(5);
  for (uint32 i = 0; i < 5; i++)
  {
    vmm_map_page(memory + i * 4096, 0x1500000 + i * 4096);
  }
  printf("virt to phys: %x\n", vmm_virtual_to_physical(0x1500000));
  memory = 0x1500000;
  memset(memory, 0, 4096 * 5);
  memcpy(memory, buf, 512);

  uint32 bytes_read = 0;
  ;
  /* load image into memory */
  // printf("size: %d,%d\n", main_thread->image_size,main_thread->image_size / 512);
  for (i = 1; i <= main_thread->image_size / 512; i++)
  {
    printf("printing %d, %d, %d\n", i, fd, main_thread->image_size / 512);
    bytes_read = vfs_read_file(fd, memory + 512 * i, 512);
    if (bytes_read == 0)
      break;
  }
  // printf("image base: %x, memory: %x\n", nt_headers->OptionalHeader.ImageBase, memory);

  /* map page into address space */
  vmm_map_page((uint32)vmm_virtual_to_physical(memory), nt_headers->OptionalHeader.ImageBase);
  printf("mapping memory: %x to: %x\n", nt_headers->OptionalHeader.ImageBase + 4096, (uint32)vmm_virtual_to_physical(memory) + 4096);
  vmm_map_page((uint32)vmm_virtual_to_physical(memory) + 4096, nt_headers->OptionalHeader.ImageBase + 4096);

  /* load and map rest of image */
  i = 2;
  bytes_read = 1;
  while (bytes_read > 0)
  {
    /* allocate new frame */
    unsigned char *cur = (unsigned char *)pmm_alloc_block();
    vmm_map_page(cur, 0x1500000);
    cur = 0x1500000;
    /* read block */
    int curBlock = 0;
    for (curBlock = 0; curBlock < 8; curBlock++)
    {
      bytes_read = vfs_read_file(fd, cur + 512 * curBlock, 512);
      if (bytes_read == 0)
        break;
    }
    /* map page into process address space */
    printf("mapping to: %x\n", nt_headers->OptionalHeader.ImageBase + i * 4096);
    vmm_map_page((uint32)vmm_virtual_to_physical(cur), nt_headers->OptionalHeader.ImageBase + i * 4096);
    i++;
  }

  /* Create userspace stack (process esp=0x100000) */
  void *stack =
      (void *)(nt_headers->OptionalHeader.ImageBase + nt_headers->OptionalHeader.SizeOfImage + PAGE_SIZE);
  void *stack_phys = (void *)pmm_alloc_block();

  /* map user process stack space */
  vmm_map_page((uint32)stack_phys, (uint32)stack);
  vmm_switch_page_directory(prev_page_directory);

  /* final initialization */
  main_thread->initial_stack = stack;
  main_thread->frame.esp = (uint32)main_thread->initial_stack;
  main_thread->frame.ebp = main_thread->frame.esp;

  /* close file and return process ID */
  vfs_close_file(fd);
  return process->id;
}

uint32 create_kernel_process(void *function)
{
  page_directory_t *address_space = NULL;
  process_t *process;
  thread_t *main_thread = 0;
  uint8 *memory = 0;
  uint8 buf[512];
  uint32 i = 0;

  address_space = vmm_create_address_space();
  if (!address_space)
  {
    return 0;
  }
  vmm_copy_kernel(address_space);
  // prev_page_directory = vmm_get_current_directory();
  // vmm_switch_page_directory(vmm_virtual_to_physical(address_space));
  // uint32 ptr = malloc(32);
  // printf("ptr: %x\n", ptr);
  // free(ptr);
  // vmm_switch_page_directory(prev_page_directory);

  process = get_current_process();
  process->id = 1;
  process->page_directory = address_space;
  process->priority = 1;
  process->status = RUNNING;
  process->thread_count = 1;

  main_thread = &process->threads[0];
  main_thread->kernel_stack = 0;
  main_thread->parent = process;
  main_thread->priority = 1;
  main_thread->state = RUNNING;
  main_thread->initial_stack = 0;
  main_thread->stack_limit = (void *)((uint32)main_thread->initial_stack + 4096);
  memset(&main_thread->frame, 0, sizeof(trap_frame_t));
  main_thread->frame.eip = function;
  main_thread->frame.flags = 0x200;
  void *stack = (void *)0x81000000; // DONT FORGET WHEN TRYING USER MODE OR MULTIPLE PROCESSES
  // void *stack_phys = (void *)pmm_alloc_block();

  // vmm_map_page(address_space, stack_phys, stack);

  main_thread->initial_stack = (uint32)stack + 4096;
  main_thread->frame.esp = main_thread->initial_stack;
  main_thread->frame.ebp = main_thread->frame.esp;
  // printf("stack_phys: %x\n", stack_phys);

  return process->id;
}

extern change_registers(uint16 ax);
extern ret_to_user(uint32 process_stack, uint32 entry_point);
extern ret_to_kernel(uint32 process_stack, uint32 entry_point);

void execute_process()
{
  printf("executing\n");
  process_t *process = 0;
  uint32 entry_point = 0;
  uint32 process_stack = 0;

  /* get running process */
  process = get_current_process();
  if (process->id == PROCESS_INVALID_ID)
    return;
  if (!process->page_directory)
    return;

  /* get esp and eip of main thread */
  entry_point = process->threads[0].frame.eip;
  process_stack = process->threads[0].frame.esp;

  /* switch to process address space */
  asm volatile("cli");
  // printf("proc_stack: %x,%x, entry_point: %x,%x\n", process_stack, vmm_virtual_to_physical(process->page_directory, process_stack), entry_point, vmm_virtual_to_physical(process->page_directory, entry_point));
  // printf("pagedir: %x\n", process->page_directory);
  // vmm_map_page(process->page_directory, 0x80000000, 0x80000000);
  prev_page_directory = vmm_get_current_directory();
  vmm_switch_page_directory(vmm_virtual_to_physical(process->page_directory));
  // Idk why I need to map the manually even though the kernel is copied but I hope that it won't bring trouble further down the road
  // ioapic_map_to_virtual(vmm_get_current_directory());
  // lapic_map_to_virtual(vmm_get_current_directory());
  // init_keyboard();

  // pmm_load_PDBR((physical_addr)process->page_directory);
  // uint32* ptr = 0x50000000;
  // *ptr = 0xCAFEBABE;
  // printf("exists\n");
  change_registers(0x23);
  asm volatile("sti");

  /* execute process in user mode */
  // asm volatile("mov $0x23, %%ax\n\t"
  //              "mov %%ax, %%ds\n\t"
  //              "mov %%ax, %%es\n\t"
  //              "mov %%ax, %%fs\n\t"
  //              "mov %%ax, %%gs\n\t"
  //              "push $0x23\n\t"
  //              "push %0\n\t"
  //              "push 0x200\n\t"
  //              "push $0x1b\n\t"
  //              "push %1\n\t"
  //              "iretd" : : "r"(process_stack), "r"(entry_point) : "%ax", "%ds", "%es", "%fs", "gs");
  // change_registers(0x23);
  // ret_to_user(process_stack, entry_point);
  // printf("switched space address\n");
  ret_to_user(process_stack, entry_point);
  // ret_to_kernel(process_stack, entry_point);
  // asm volatile("push %0\n\t"
  //              "push %1\n\t"
  //              "jmp %2\n\t" : : "r"(entry_point), "r"(process_stack), "r"(ret_to_user) : "%esp");
  // asm volatile(
  //     "push $0x23\n\t"
  //     "push %0\n\t"
  //     "push 0x200\n\t"
  //     "push $0x1b\n\t"
  //     "push %1\n\t"
  //     "iretd" : : "r"(process_stack), "r"(entry_point));
  // __asm {
  //               mov     ax, 0x23		; user mode data selector is 0x20 (GDT entry 3). Also sets RPL to 3
  //               mov     ds, ax
  //               mov     es, ax
  //               mov     fs, ax
  //               mov     gs, ax
  //               ;
  //               ; create stack frame
  //               ;
  //               push   0x23			; SS, notice it uses same selector as above
  //               push   [procStack]		; stack
  //               push    0x200			; EFLAGS
  //               push    0x1b			; CS, user mode code selector is 0x18. With RPL 3 this is 0x1b
  //               push    [entryPoint]	; EIP
  //               iretd
  // }
}

extern void return_to_main();

void terminate_process()
{
  // printf("returning\n");
  process_t *cur = &current_process;
  if (cur->id == PROCESS_INVALID_ID)
    return;

  /* release threads */
  int i = 0;
  thread_t *p_thread = &cur->threads[i];

  /* get physical address of stack */
  // page_directory_t* prev_page_directory = cur->page_directory;
  // cur->page_directory = 0xFFFFFFFD;
  void *stack_frame = vmm_virtual_to_physical((uint32)p_thread->initial_stack);

  /* unmap and release stack memory */
  // vmm_unmap_physical_address(cur->page_directory, (uint32)p_thread->initial_stack); // TODO: checkout this function
  // pmm_free_block(stack_frame); // vmm_virtual_to_physical not working correctly as it results in 0
  // vmm_switch_page_directory(prev_page_directory);
  vmm_free_physical_from_directory(cur->page_directory);
  /* unmap and release image memory */
  // for (uint32 page = 0; page < p_thread->image_size / PAGE_SIZE; page++)
  // {
  //   uint32 phys = 0;
  //   uint32 virt = 0;

  //   /* get virtual address of page */
  //   virt = p_thread->image_base + (page * PAGE_SIZE);

  //   /* get physical address of page */
  //   phys = (uint32)vmm_get_physical_address(cur->page_directory, virt);

  //   /* unmap and release page */
  //   vmm_unmap_physical_address(cur->page_directory, virt);
  //   pmm_free_block((void *)phys);
  // }

  /* restore kernel selectors */
  // asm volatile("cli\n\t");
  //              "mov $0x10, %%eax\n\t"
  //              "mov %%ax, %%ds\n\t"
  //              "mov %%ax, %%es\n\t"
  //              "mov %%ax, %%fs\n\t"
  //              "mov %%ax, %%gs\n\t"
  //              "sti\n\t" : : : "%eax", "%ax", "ds", "es", "fs", "gs");
  asm volatile("cli");
  change_registers(0x10);
  asm volatile("sti");

  /* return to kernel command shell */
  return_to_main();

  printf("Exit command recieved; demo halted\n");
  for (;;)
    ;
}
