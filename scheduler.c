#include "scheduler.h"
#include "heap.h"
#include "isr.h"
#include "idt.h"
#include "paging.h"
#include "lapic.h"

thread_control_block_t *current_tasks_TCB[NUM_OF_CORES]; // Each index corresponds to a core id
thread_control_block_t *first_high_priority_task_TCB;
thread_control_block_t *first_low_priority_task_TCB;
// thread_control_block_t **current_low_task_TCB = 0;
// thread_control_block_t **current_high_task_TCB = 0;
thread_control_block_t *terminated_task_list = 0;
uint8 ap_awaken = 0;
uint32 id = 0;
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

void initialize_multitasking()
{
  ap_awaken = 1;
  thread_control_block_t *main_task_TCB = (thread_control_block_t *)malloc(sizeof(thread_control_block_t));
  current_tasks_TCB[get_core_id()] = main_task_TCB;

  main_task_TCB->kernel_top_stack = NULL;
  main_task_TCB->virtual_address_space = NULL; // irrelavent for now
  main_task_TCB->next_task = NULL;
  main_task_TCB->status = RUNNING;
  main_task_TCB->page_table = initialize_page_table();
  main_task_TCB->id = id++;
  main_task_TCB->priority = HIGH_PRIORITY;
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

  push_task(&first_high_priority_task_TCB, new_task);

  printf("tasksi1: ");
  thread_control_block_t *current_task_to_print = first_high_priority_task_TCB;
  while (current_task_to_print != NULL)
  {
    printf("%d, ", current_task_to_print->id);
    current_task_to_print = current_task_to_print->next_task;
  }
  printf("; ");

  if (!ap_awaken)
    return;

  // if (priority == HIGH_PRIORITY)
  // {
  //   if (first_high_priority_task_TCB == NULL)
  //   {
  //     for (uint8 i = BSP_ID; i < NUM_OF_CORES; i++)
  //     {
  //       if (current_tasks_TCB[i]->priority == LOW_PRIORITY)
  //       {
  //         // TODO: If i == core_id then yield otherwise IPI to the other core
  //         if (i == get_core_id())
  //         {
  //           yield(new_task, i);
  //         }
  //         else
  //         {
  //           ipi_buffer[i].data = (void *)new_task;
  //           ipi_buffer[i].type = IPI_SWITCH_TASK;
  //           ipi_buffer[i].done = 0;

  //           lapic_write_reg(LAPIC_ICR_HIGH, i << 24);
  //           lapic_write_reg(LAPIC_ICR_LOW, 0xFF);
  //           do
  //           {
  //             asm volatile("pause" : : : "memory");
  //           } while (!(ipi_buffer[i].done));
  //         }
  //         break;
  //       }
  //     }
  //   }
  //   push_task(&first_high_priority_task_TCB, new_task);
  // }
  // else if (priority == LOW_PRIORITY)
  // {
  //   push_task(&first_low_priority_task_TCB, new_task);
  // } // there's no other option currently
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
uint8 waiting = 0;
void wait_ticks(uint32 amount)
{
  const end_tick = ticks + amount;
  while (ticks <= end_tick)
  {
  }
  waiting = 0;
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
  printf("tasks1: ");
  thread_control_block_t *current_task_to_print = first_high_priority_task_TCB;
  while (current_task_to_print != NULL)
  {
    printf("%d, ", current_task_to_print->id);
    current_task_to_print = current_task_to_print->next_task;
  }
  printf("; ");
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
  printf("tasks2: ");
  current_task_to_print = first_high_priority_task_TCB;
  while (current_task_to_print != NULL)
  {
    printf("%d, ", current_task_to_print->id);
    current_task_to_print = current_task_to_print->next_task;
  }
  printf("; ");
  thread_control_block_t *next_task = NULL;
  if (first_high_priority_task_TCB != NULL)
  {
    next_task = pop_task_from_beginning(&first_high_priority_task_TCB);
  }
  else if (first_low_priority_task_TCB != NULL)
  {
    next_task = pop_task_from_beginning(&first_low_priority_task_TCB);
  } // handle else (idle task)
  printf("tasks3: ");
  current_task_to_print = first_high_priority_task_TCB;
  while (current_task_to_print != NULL)
  {
    printf("%d, ", current_task_to_print->id);
    current_task_to_print = current_task_to_print->next_task;
  }
  printf("; ");
  return next_task;
}

uint32 schedule()
{
  ticks++;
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
    printf("deleted:%d;", temp->id);
    terminated_task_list = terminated_task_list->next_task;
    delete_task(&terminated_task_list, temp);
    free(temp->stack_start);
    free(temp);
  }

  thread_control_block_t *next_BSP_task = process_next_task(BSP_ID);
  printf("id:%d;", next_BSP_task->id);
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