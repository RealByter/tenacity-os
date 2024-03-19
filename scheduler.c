#include "scheduler.h"
#include "heap.h"
#include "isr.h"
#include "idt.h"
#include "gdt.h"
#include "paging.h"
#include "lapic.h"
#include "image.h"
#include "vfs.h"
#include "user_interface.h"
#include "elf.h"
#include "hhdm.h"
#include "gdt.h"
#include "spinlock.h"
#include "filesystem_menu.h"

uint8 scheduling_activated = 0;
process_t **current_processes = NULL;
uint32 id_counter = 0;

process_t *terminated_process_list = NULL;
uint32 terminated_process_list_lock = 0;

process_t *process_list = NULL;
uint32 process_list_lock = 0;

process_t *idle_process = NULL;

void task_start_up_function(void (*function)(void), uint32 argc, ...)
{
  uint32 *argv = (uint32 *)&argc + 1;
  for (uint32 i = 0; i < argc; i++)
  {
    asm volatile("push %0" : : "r"(argv[i]));
  }
  function();
  for (uint32 i = 0; i < argc; i++)
  {
    asm volatile("pop %%ebx" : : : "%ebx");
  }

  terminate_process();
}

uint32 handle_ipi_schedule()
{
  if (ipi_buffer[get_core_id()].type == IPI_SWITCH_PROCESS)
  {
    ipi_buffer[get_core_id()].pending = 0;
    return ipi_buffer[get_core_id()].data;
  }
}

extern uint32 idle_process_addr;

void initialize_multiprocessing()
{
  heap_acquire_lock();
  process_t *main_process = malloc(sizeof(process_t));
  heap_release_lock();
  memset(main_process, 0x00, sizeof(process_t));
  main_process->page_directory_physical = vmm_get_current_directory();
  hhdm_acquire_lock();
  main_process->page_directory = hhdm_assign_page(main_process->page_directory_physical);
  hhdm_release_lock();
  main_process->id = ++id_counter;
  main_process->initial_priority = 10;
  main_process->priority = main_process->initial_priority;
  main_process->type = KERNEL_SPACE;
  main_process->status = RUNNING;
  if (get_core_id() != 0)
  {
    uint32 esp = 0;
    asm volatile("mov %%esp, %0" : "=r"(esp) : : "%esp");
    main_process->initial_kernel_stack = (esp / 4096) * 4096;
  }

  if (current_processes == NULL)
  {
    heap_acquire_lock();
    current_processes = malloc(sizeof(process_t *) * lapic_get_cores_num());
    heap_release_lock();
  }
  current_processes[get_core_id()] = main_process;

  if (idle_process == NULL)
  {
    heap_acquire_lock();
    idle_process = malloc(sizeof(process_t));
    heap_release_lock();
    memset(idle_process, 0x00, sizeof(process_t));

    page_directory_t *address_space = vmm_create_address_space();
    vmm_copy_kernel(address_space);
    idle_process->page_directory_physical = vmm_virtual_to_physical(address_space);
    idle_process->page_directory = address_space;

    hhdm_acquire_lock();
    idle_process->initial_kernel_stack = hhdm_alloc_page();
    hhdm_release_lock();
    memset(idle_process->initial_kernel_stack, 0x00, 4096);
    idle_process->kernel_stack = idle_process->initial_kernel_stack + 4096;

    registers_t *context = (registers_t *)((uint32)idle_process->kernel_stack - sizeof(registers_t) + sizeof(uint32) * 2);
    context->eip = &idle_process_addr;
    context->esp = (uint32) & (context->esp);
    context->cs = 0x08;
    context->eflags = 0x202;
    idle_process->kernel_stack = (uint32)context;
  }

  if (get_core_id() == 0)
  {
    scheduling_activated++;
  }
}

process_t *pop_process_from_beginning(process_t **head)
{
  if (*head == NULL)
  {
    // return current_tasks_TCB[get_core_id()];
    return NULL;
  }

  process_t *temp = *head;
  *head = temp->next;
  temp->next = NULL;
  return temp;
}

process_t *pop_process_from_end(process_t **head)
{
  process_t *end = *head;
  process_t *prev = NULL;
  while (end->next != NULL)
  {
    prev = end;
    end = end->next;
  }

  prev->next = NULL;
  return end;
}

process_t *delete_process(process_t **head, process_t *task)
{
  if (*head == task)
  {
    return pop_process_from_beginning(head);
  }

  if (task->next == NULL)
  {
    return pop_process_from_end(head);
  }

  process_t *temp = *head;
  process_t *prev = NULL;

  while (temp != NULL && temp != task)
  {
    prev = temp;
    temp = temp->next;
  }

  if (temp == NULL)
  {
    return;
  }

  prev->next = temp->next;
  return temp;
}

void push_process(process_t **head, process_t *process)
{
  process->next = NULL;
  if (*head == NULL)
  {
    *head = process;
    return;
  }

  process_t *current = *head;
  while (current->next != NULL)
  {
    current = current->next;
  }
  current->next = process;

  // current = *head;
  // printf("list\n");
  // while(current != NULL)
  // {
  //   printf("%x;%d\n", current, current->id);
  //   current = current->next;
  // }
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

process_t *process_next_process(uint32 core_id)
{
  if (current_processes[core_id]->id != 0) // idle task
  {
    if (current_processes[core_id]->status == DEAD)
    {
      acquire_spinlock(&terminated_process_list_lock);
      push_process(&terminated_process_list, current_processes[core_id]);
      release_spinlock(&terminated_process_list_lock);
    }
    else
    {
      current_processes[core_id]->status = READY;
      current_processes[core_id]->priority = current_processes[core_id]->initial_priority;
      push_process(&process_list, current_processes[core_id]);
    }
  }

  process_t *temp = process_list;
  process_t *next_process = temp;
  while (temp != NULL)
  {
    if (temp->priority < next_process->priority)
    {
      next_process = temp;
    }

    temp = temp->next;
  }

  if (next_process != NULL)
  {
    delete_process(&process_list, next_process);
    return next_process;
  }
  else
  {
    return idle_process;
  }
}

void cleanup_terminated_processes()
{
  process_t *temp = NULL;
  while (1)
  {
    asm volatile("cli");
    acquire_spinlock(&terminated_process_list_lock);
    heap_acquire_lock();
    hhdm_acquire_lock();
    while (terminated_process_list != NULL)
    {
      temp = pop_process_from_beginning(&terminated_process_list);
      if (temp->type == USER_SPACE)
      {
        physical_addr prev_page_directory = vmm_get_current_directory();
        vmm_scheduler_switch_page_directory(temp->page_directory_physical);
        vmm_free_physical_from_directory();
        vmm_scheduler_switch_page_directory(prev_page_directory);
      }

      if (temp->initial_kernel_stack != NULL)
      {
        hhdm_free_page(temp->initial_kernel_stack);
      }
      hhdm_free_page(temp->page_directory);
      free(temp);
    }
    hhdm_release_lock();
    heap_release_lock();
    release_spinlock(&terminated_process_list_lock);
    asm volatile("sti");
    wait_ticks(1);
  }
}

void age_processes()
{
  acquire_spinlock(&process_list_lock);
  process_t *temp = process_list;
  while (temp != NULL)
  {
    temp->priority = temp->priority == 0 ? 0 : temp->priority - 1;
    temp = temp->next;
  }
  release_spinlock(&process_list_lock);
}

process_t *schedule()
{
  uint32 core_id = get_core_id();
  if (core_id == 0)
    ticks++;
  if (core_id == 0 && !scheduling_activated)
    return 0;

  acquire_spinlock(&process_list_lock);
  process_t *next_process = process_next_process(core_id);
  release_spinlock(&process_list_lock);

  if (current_processes[core_id]->id == next_process->id)
    next_process = NULL;

  if (core_id == 0)
    age_processes();
  return next_process;
}

uint32 create_process(char *process_name)
{
  sint32 fd;
  page_directory_t *address_space = 0;
  heap_acquire_lock();
  process_t *process = malloc(sizeof(process_t));
  heap_release_lock();
  memset(process, 0x00, sizeof(process_t));
  thread_t *main_thread = 0;
  uint8 buf[100];

  address_space = vmm_create_address_space();
  if (!address_space)
  {
    return 0;
  }
  vmm_copy_kernel(address_space);

  /* open file */
  fd = vfs_open_file(process_name, "r");
  if (fd < 0)
  {
    return fd;
  }

  /* read 512 bytes into buffer */
  sint32 result = vfs_read_file(fd, buf, 100);
  if (result < 0)
  {
    return result;
  }
  if (!elf_check_supported(buf))
  {
    vfs_close_file(fd);
    return 0;
  }
  physical_addr prev_page_directory = vmm_get_current_directory();
  vmm_switch_page_directory(vmm_virtual_to_physical(address_space));
  void *entry_point = elf_load_exec(buf, fd);

  /* create PCB */
  process->id = ++id_counter;
  process->page_directory_physical = vmm_virtual_to_physical(address_space);
  process->page_directory = address_space;
  process->initial_priority = 10; // user tasks have the lowest priority
  process->priority = process->initial_priority;
  process->status = READY;
  hhdm_acquire_lock();
  process->initial_kernel_stack = hhdm_alloc_page();
  hhdm_release_lock();
  memset(process->initial_kernel_stack, 0x00, 4096);
  process->kernel_stack = process->initial_kernel_stack + 4096;
  process->initial_user_stack = 0x800000 - 0x1000; // just below the program
  memset(process->initial_user_stack, 0x00, 4096);
  process->user_stack = process->initial_user_stack + 4096;
  process->type = USER_SPACE;

  registers_t *context = (uint32 *)((uint32)process->kernel_stack - sizeof(registers_t));
  context->eip = entry_point;
  context->esp = process->kernel_stack;
  context->user_esp = process->user_stack;
  context->user_ss = 0x23;
  context->cs = 0x1b;
  context->eflags = 0x202;
  process->kernel_stack = context;

  vmm_switch_page_directory(prev_page_directory);

  /* close file and return process ID */
  vfs_close_file(fd);
  acquire_spinlock(&process_list_lock);
  push_process(&process_list, process);
  release_spinlock(&process_list_lock);
  return process->id;
}

uint32 create_task(void *function, uint8 priority, uint32 argc, ...)
{
  uint32 *argv = (uint32 *)&argc + 1;

  page_directory_t *address_space = NULL;
  heap_acquire_lock();
  process_t *process = malloc(sizeof(process_t));
  heap_release_lock();
  memset(process, 0x00, sizeof(process_t));
  address_space = vmm_create_address_space();
  if (!address_space)
  {
    return 0;
    free(process);
  }
  vmm_copy_kernel(address_space);

  process->id = ++id_counter;
  process->page_directory_physical = vmm_virtual_to_physical(address_space);
  process->page_directory = address_space;
  process->initial_priority = priority;
  process->priority = process->initial_priority;
  process->status = READY;
  hhdm_acquire_lock();
  process->initial_kernel_stack = hhdm_alloc_page();
  hhdm_release_lock();
  memset(process->initial_kernel_stack, 0x00, 4096);
  process->kernel_stack = process->initial_kernel_stack + 4096;
  process->type = KERNEL_SPACE;

  uint32 *stack = (uint32 *)(process->kernel_stack);
  for (uint32 i = 0; i < argc; i++)
  {
    *(--stack) = argv[i];
  }
  *(--stack) = argc;
  *(--stack) = (uint32)function;
  *(--stack) = 0;                                                                                   // need to figure out why putting a zero here works (guess: this is where the eip gets pushed)
  registers_t *context = (registers_t *)((uint32)stack - sizeof(registers_t) + sizeof(uint32) * 2); // without the user_esp and user_ss
  context->eip = (uint32)task_start_up_function;
  context->esp = (uint32) & (context->esp);
  context->cs = 0x08;
  context->eflags = 0x202;
  process->kernel_stack = (uint32)context;

  acquire_spinlock(&process_list_lock);
  push_process(&process_list, process);
  release_spinlock(&process_list_lock);
  return process->id;
}

extern void ret_to_user(uint32 entry_point, uint32 user_stack);
extern void change_registers(uint16 value);

uint8 running_manually = 0;
uint32 main_stack = 0;
uint32 prev_page_directory = NULL;

void execute_process(sint32 pid)
{
  process_t *process = process_list;
  uint32 entry_point = 0;
  uint32 user_stack = 0;
  while (process != NULL && process->id != pid)
  {
    process = process->next;
  }

  if (process == NULL)
  {
    return;
  }

  if (!main_stack)
  {
    main_stack = hhdm_alloc_pages(2) + 4096 * 2;
  }

  prev_page_directory = vmm_get_current_directory();
  vmm_switch_page_directory(process->page_directory_physical);
  tss_list[get_core_id()].esp0 = process->kernel_stack + sizeof(registers_t);
  registers_t *context = process->kernel_stack;
  running_manually = 1;
  if (current_processes == NULL)
  {
    heap_acquire_lock();
    current_processes = malloc(sizeof(process_t *) * lapic_get_cores_num());
    heap_release_lock();
  }
  current_processes[get_core_id()] = process;
  delete_process(&process_list, process);
  entry_point = context->eip;
  user_stack = context->user_esp;
  change_registers(0x23);
  ret_to_user(entry_point, user_stack);
}

void terminate_process()
{
  if (running_manually)
  {
    running_manually = 0;
    asm volatile("mov %0, %%esp" : : "r"(main_stack) : "%esp");
    vmm_free_physical_from_directory();
    heap_acquire_lock();
    vmm_switch_page_directory(prev_page_directory);
    hhdm_free_page(current_processes[get_core_id()]->initial_kernel_stack);
    hhdm_free_page(current_processes[get_core_id()]->page_directory);
    heap_release_lock();
    free(current_processes[get_core_id()]);
    current_processes[get_core_id()] = NULL;
    change_registers(0x10);
    run_filesystem_menu();
  }
  current_processes[get_core_id()]->status = DEAD;
  while (1)
    ;
}