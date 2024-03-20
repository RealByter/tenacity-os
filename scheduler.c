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
thread_t **current_threads = NULL;
uint32 id_counter = 0;

thread_t *terminated_threads_list = NULL;
uint32 terminated_threads_list_lock = 0;

thread_t *threads_list = NULL;
uint32 threads_list_lock = 0;

thread_t *idle_thread = NULL;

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

void initialize_multithreading()
{
  heap_acquire_lock();
  process_t *main_process = malloc(sizeof(process_t));
  thread_t *main_thread = malloc(sizeof(thread_t));
  heap_release_lock();
  memset(main_process, 0x00, sizeof(process_t));
  memset(main_thread, 0x00, sizeof(thread_t));
  main_process->page_directory_physical = vmm_get_current_directory();
  hhdm_acquire_lock();
  main_process->page_directory = hhdm_assign_page(main_process->page_directory_physical);
  hhdm_release_lock();
  main_process->ppid = ++id_counter;
  main_thread->pid = ++id_counter;
  main_thread->initial_priority = 10;
  main_thread->priority = main_thread->initial_priority;
  main_process->type = KERNEL_SPACE;
  main_thread->status = RUNNING;
  main_thread->parent = main_process;
  main_process->threads = main_thread;
  main_process->thread_count = 1;

  if (get_core_id() != 0)
  {
    uint32 esp = 0;
    asm volatile("mov %%esp, %0" : "=r"(esp) : : "%esp");
    main_thread->initial_kernel_stack = (esp / 4096) * 4096;
  }

  if (current_threads == NULL)
  {
    heap_acquire_lock();
    current_threads = malloc(sizeof(process_t *) * lapic_get_cores_num());
    heap_release_lock();
  }
  current_threads[get_core_id()] = main_thread;

  if (idle_thread == NULL)
  {
    heap_acquire_lock();
    idle_thread = malloc(sizeof(thread_t));
    process_t *idle_process = malloc(sizeof(process_t));
    heap_release_lock();
    memset(idle_thread, 0x00, sizeof(thread_t));
    memset(idle_process, 0x00, sizeof(process_t));

    page_directory_t *address_space = vmm_create_address_space();
    vmm_copy_kernel(address_space);
    idle_process->page_directory_physical = vmm_virtual_to_physical(address_space);
    idle_process->page_directory = address_space;

    hhdm_acquire_lock();
    idle_thread->initial_kernel_stack = hhdm_alloc_page();
    hhdm_release_lock();
    memset(idle_thread->initial_kernel_stack, 0x00, 4096);
    idle_thread->kernel_stack = idle_thread->initial_kernel_stack + 4096;

    registers_t *context = (registers_t *)((uint32)idle_thread->kernel_stack - sizeof(registers_t) + sizeof(uint32) * 2);
    context->eip = &idle_process_addr;
    context->esp = (uint32) & (context->esp);
    context->cs = 0x08;
    context->eflags = 0x202;
    idle_thread->kernel_stack = (uint32)context;

    idle_thread->parent = idle_process;
    idle_process->threads = idle_thread;
  }

  if (get_core_id() == 0)
  {
    scheduling_activated++;
  }
  
}

thread_t *pop_thread_from_beginning(thread_t **head)
{
  if (*head == NULL)
  {
    // return current_tasks_TCB[get_core_id()];
    return NULL;
  }

  thread_t *temp = *head;
  *head = temp->next;
  temp->next = NULL;
  return temp;
}

thread_t *pop_thread_from_end(thread_t **head)
{
  thread_t *end = *head;
  thread_t *prev = NULL;
  while (end->next != NULL)
  {
    prev = end;
    end = end->next;
  }

  prev->next = NULL;
  return end;
}

thread_t *delete_thread(thread_t **head, thread_t *task)
{
  if (*head == task)
  {
    return pop_thread_from_beginning(head);
  }

  if (task->next == NULL)
  {
    return pop_thread_from_end(head);
  }

  thread_t *temp = *head;
  thread_t *prev = NULL;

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

void push_thread(thread_t **head, thread_t *thread)
{
  thread->next = NULL;
  if (*head == NULL)
  {
    *head = thread;
    return;
  }

  thread_t *current = *head;
  while (current->next != NULL)
  {
    current = current->next;
  }
  current->next = thread;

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

thread_t *process_next_thread(uint32 core_id)
{
  if (current_threads[core_id]->pid != 0) // idle task
  {
    if (current_threads[core_id]->status == DEAD)
    {
      acquire_spinlock(&terminated_threads_list_lock);
      push_thread(&terminated_threads_list, current_threads[core_id]);
      release_spinlock(&terminated_threads_list_lock);
    }
    else
    {
      current_threads[core_id]->priority = current_threads[core_id]->initial_priority;
      current_threads[core_id]->status = READY;
      push_thread(&threads_list, current_threads[core_id]);
    }
  }

  thread_t *temp = threads_list;
  thread_t *next_thread = temp;
  while (temp != NULL)
  {
    if (temp->priority < next_thread->priority)
    {
      next_thread = temp;
    }

    temp = temp->next;
  }

  if (next_thread != NULL)
  {
    delete_thread(&threads_list, next_thread);
    return next_thread;
  }
  else
  {
    return idle_thread;
  }
}

void cleanup_terminated_threads()
{
  thread_t *temp = NULL;
  while (1)
  {
    asm volatile("cli");
    acquire_spinlock(&terminated_threads_list_lock);
    heap_acquire_lock();
    hhdm_acquire_lock();
    while (terminated_threads_list != NULL)
    {
      temp = pop_thread_from_beginning(&terminated_threads_list);
      if (temp->parent->threads == temp)
      {
        acquire_spinlock(&threads_list_lock);
        thread_t *prev = NULL;
        thread_t *current = temp->next_thread;
        while (current != NULL)
        {
          delete_thread(&threads_list, current);
          if (current->initial_kernel_stack != NULL)
          {
            hhdm_free_page(current->initial_kernel_stack);
          }
          prev = current;
          current = current->next_thread;
          free(prev);
        }
        release_spinlock(&threads_list_lock);

        if (temp->parent->type == USER_SPACE)
        {
          physical_addr prev_page_directory = vmm_get_current_directory();
          vmm_scheduler_switch_page_directory(temp->parent->page_directory_physical);
          vmm_free_physical_from_directory();
          vmm_scheduler_switch_page_directory(prev_page_directory);
        }

        hhdm_free_page(temp->parent->page_directory);
        free(temp->parent);
        hhdm_free_page(temp->initial_kernel_stack);
        free(temp);
      }
      else
      {
        hhdm_free_page(temp->initial_kernel_stack);
        thread_t *current = temp->parent->threads;
        thread_t *prev = NULL;

        while (current != NULL && current != temp)
        {
          prev = current;
          current = current->next;
        }

        temp->parent->thread_count--;
        prev->next_thread = current->next_thread;
        free(temp);
      }
    }
    hhdm_release_lock();
    heap_release_lock();
    release_spinlock(&terminated_threads_list_lock);
    asm volatile("sti");
    wait_ticks(1);
  }
}

void age_processes()
{
  acquire_spinlock(&threads_list_lock);
  thread_t *temp = threads_list;
  while (temp != NULL)
  {
    temp->priority = temp->priority == 0 ? 0 : temp->priority - 1;
    temp = temp->next;
  }
  release_spinlock(&threads_list_lock);
}

process_t *schedule()
{
  uint32 core_id = get_core_id();
  if (core_id == 0)
    ticks++;
  if (core_id == 0 && !scheduling_activated)
    return 0;

  acquire_spinlock(&threads_list_lock);
  thread_t *next_thread = process_next_thread(core_id);
  release_spinlock(&threads_list_lock);

  if (current_threads[core_id]->pid == next_thread->pid)
    next_thread = NULL;

  if (core_id == 0)
    age_processes();
  return next_thread;
}

uint32 create_process(char *process_name)
{
  sint32 fd;
  page_directory_t *address_space = 0;
  heap_acquire_lock();
  process_t *process = malloc(sizeof(process_t));
  thread_t *thread = malloc(sizeof(thread_t));
  heap_release_lock();
  memset(process, 0x00, sizeof(process_t));
  memset(thread, 0x00, sizeof(thread_t));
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
  process->ppid = ++id_counter;
  thread->pid = ++id_counter;
  process->page_directory_physical = vmm_virtual_to_physical(address_space);
  process->page_directory = address_space;
  thread->initial_priority = 10; // user tasks have the lowest priority
  thread->priority = thread->initial_priority;
  thread->status = READY;
  hhdm_acquire_lock();
  thread->initial_kernel_stack = hhdm_alloc_page();
  hhdm_release_lock();
  memset(thread->initial_kernel_stack, 0x00, 4096);
  thread->kernel_stack = thread->initial_kernel_stack + 4096;
  thread->initial_user_stack = 0x800000 - 0x1000; // just below the program
  memset(thread->initial_user_stack, 0x00, 4096);
  thread->user_stack = thread->initial_user_stack + 4096;
  process->type = USER_SPACE;
  thread->parent = process;
  process->threads = thread;
  process->thread_count = 1;

  registers_t *context = (uint32 *)((uint32)thread->kernel_stack - sizeof(registers_t));
  context->eip = entry_point;
  context->esp = thread->kernel_stack;
  context->user_esp = thread->user_stack;
  context->user_ss = 0x23;
  context->cs = 0x1b;
  context->eflags = 0x202;
  thread->kernel_stack = context;

  vmm_switch_page_directory(prev_page_directory);

  /* close file and return process ID */
  vfs_close_file(fd);
  acquire_spinlock(&threads_list_lock);
  push_thread(&threads_list, thread);
  release_spinlock(&threads_list_lock);
  return thread->pid;
}

uint32 create_task(void *function, uint8 priority, uint32 argc, ...)
{
  uint32 *argv = (uint32 *)&argc + 1;

  page_directory_t *address_space = NULL;
  heap_acquire_lock();
  process_t *process = malloc(sizeof(process_t));
  thread_t *thread = malloc(sizeof(thread_t));
  heap_release_lock();
  memset(process, 0x00, sizeof(process_t));
  memset(thread, 0x00, sizeof(thread_t));
  address_space = vmm_create_address_space();
  if (!address_space)
  {
    return 0;
    free(process);
  }
  vmm_copy_kernel(address_space);

  process->ppid = ++id_counter;
  thread->pid = ++id_counter;
  process->page_directory_physical = vmm_virtual_to_physical(address_space);
  process->page_directory = address_space;
  thread->initial_priority = priority;
  thread->priority = thread->initial_priority;
  thread->status = READY;
  hhdm_acquire_lock();
  thread->initial_kernel_stack = hhdm_alloc_page();
  hhdm_release_lock();
  memset(thread->initial_kernel_stack, 0x00, 4096);
  thread->kernel_stack = thread->initial_kernel_stack + 4096;
  process->type = KERNEL_SPACE;
  thread->parent = process;
  process->threads = thread;
  process->thread_count = 1;

  uint32 *stack = (uint32 *)(thread->kernel_stack);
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
  thread->kernel_stack = (uint32)context;

  acquire_spinlock(&threads_list_lock);
  push_thread(&threads_list, thread);
  release_spinlock(&threads_list_lock);
  return thread->pid;
}

extern void ret_to_user(uint32 entry_point, uint32 user_stack);
extern void change_registers(uint16 value);

uint8 running_manually = 0;
uint32 main_stack = 0;
uint32 prev_page_directory = NULL;

void execute_process(sint32 pid)
{
  uint32 entry_point = 0;
  uint32 user_stack = 0;
  acquire_spinlock(&threads_list_lock);
  thread_t *thread = threads_list;
  while (thread != NULL && thread->pid != pid)
  {
    thread = thread->next;
  }
  if (thread == NULL)
  {
    release_spinlock(&threads_list_lock);
    return;
  }
  else
  {
    delete_thread(&threads_list, thread);
    release_spinlock(&threads_list_lock);
  }

  if (!main_stack)
  {
    main_stack = hhdm_alloc_pages(2) + 4096 * 2;
  }

  prev_page_directory = vmm_get_current_directory();
  vmm_switch_page_directory(thread->parent->page_directory_physical);
  tss_list[get_core_id()].esp0 = thread->kernel_stack + sizeof(registers_t);
  registers_t *context = thread->kernel_stack;
  running_manually = 1;
  if (current_threads == NULL)
  {
    heap_acquire_lock();
    current_threads = malloc(sizeof(process_t *) * lapic_get_cores_num());
    heap_release_lock();
  }
  current_threads[get_core_id()] = thread;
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
    hhdm_free_page(current_threads[get_core_id()]->initial_kernel_stack);
    hhdm_free_page(current_threads[get_core_id()]->parent->page_directory);
    heap_release_lock();
    free(current_threads[get_core_id()]);
    current_threads[get_core_id()] = NULL;
    change_registers(0x10);
    run_filesystem_menu();
  }
  current_threads[get_core_id()]->status = DEAD;
  while (1)
    ;
}

void create_thread(void* entry_point)
{
  heap_acquire_lock();
  thread_t* thread = malloc(sizeof(thread_t));
  heap_release_lock();
  memset(thread, 0x00, sizeof(thread_t));

  physical_addr prev_page_directory = vmm_get_current_directory();
  vmm_switch_page_directory(current_threads[get_core_id()]->parent->page_directory_physical);

  thread->pid = ++id_counter;
  thread->initial_priority = 10;
  thread->priority = thread->initial_priority;
  thread->status = READY;
  hhdm_acquire_lock();
  thread->initial_kernel_stack = hhdm_alloc_page();
  hhdm_release_lock();
  memset(thread->initial_kernel_stack, 0x00, 4096);
  thread->kernel_stack = thread-> initial_kernel_stack + 4096;
  thread->initial_user_stack = 0x800000 - 0x1000 * ++current_threads[get_core_id()]->parent->thread_count;
  printf("initial user stack: %x\n", thread->initial_user_stack);
  memset(thread->initial_user_stack, 0x00, 4096);
  thread->user_stack = thread->initial_user_stack + 4096;
  thread->parent = current_threads[get_core_id()]->parent;

  registers_t* context = (uint32*)((uint32)thread->kernel_stack - sizeof(registers_t));
  context->eip = entry_point;
  context->esp = thread->kernel_stack;
  context->user_esp = thread->user_stack;
  context->user_ss = 0x23;
  context->cs = 0x1b;
  context->eflags = 0x202;
  thread->kernel_stack = context;

  printf("entry point: %x\n", entry_point);
  asm volatile("jmp created");
  asm volatile("created:");
  vmm_switch_page_directory(prev_page_directory);
  acquire_spinlock(&threads_list_lock);
  push_thread(&threads_list, thread);
  release_spinlock(&threads_list_lock);
  return thread->pid;
}