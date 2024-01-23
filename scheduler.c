#include "scheduler.h"
#include "heap.h"
#include "isr.h"
#include "idt.h"
#include "paging.h"

thread_control_block_t *first_task_TCB = 0;
thread_control_block_t* current_task_TCB = 0;
// thread_control_block_t **current_low_task_TCB = 0;
// thread_control_block_t **current_high_task_TCB = 0;
thread_control_block_t *terminated_task_list = 0;

/*
TODO:
add counter for amount of tasks in each list (maybe a struct that contains a pointer to the first task and number of tasks)
whenever a task is changed to, remove it from the list and add the previous one to the end of the correct list
that means that we need to add a priority field for a task
have a list of pointers to save the current task of each core
maybe have the scheduler make an IPI so that only one core would be responsible on scheduling instead of each core having it's scheduling algorithm run
*/


void task_start_up_function(void (*function)(void), uint32 argc, ...)
{
  uint32 *argv = (uint32 *)&argc + 1;
  for (uint32 i = 0; i < argc; i++)
  {
    asm volatile("push %0" : : "r"(argv[i]));
  }
  function();
  current_task_TCB->status = DEAD;
  while (1)
    ;
}

void initialize_multitasking()
{
  current_task_TCB = (thread_control_block_t *)malloc(sizeof(thread_control_block_t));
  first_task_TCB = current_task_TCB;

  current_task_TCB->kernel_top_stack = NULL;
  current_task_TCB->virtual_address_space = NULL; // irrelavent for now
  current_task_TCB->next_task = NULL;
  current_task_TCB->status = RUNNING;
  current_task_TCB->page_table = initialize_page_table();
}

void create_kernel_task(uint8 high_priority, void (*start_function)(void), uint32 argc, ...)
{
  uint32 *argv = (uint32 *)&argc + 1;
  thread_control_block_t *new_task = (thread_control_block_t *)malloc(sizeof(thread_control_block_t));

  new_task->stack_start = malloc(512);
  new_task->kernel_top_stack = (uint32)((uint8 *)new_task->stack_start + 512);
  new_task->virtual_address_space = NULL; // irrelavent for now
  new_task->status = READY;
  new_task->next_task = NULL;
  new_task->page_table = initialize_page_table();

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
  context->ds = KERNEL_DS;
  context->eflags = 0x202;
  new_task->kernel_top_stack = (uint32)context;

  thread_control_block_t *current = current_task_TCB;
  while (current->next_task != NULL)
  {
    current = current->next_task;
  }
  current->next_task = new_task;
}

void yield()
{
  asm volatile("cli");
  if (current_task_TCB->next_task != NULL)
  {
    switch_to_task(current_task_TCB->next_task);
  }
  else
  {
    switch_to_task(first_task_TCB);
  }
  asm volatile("sti");
}

void delete_task_from_beginning(thread_control_block_t **head)
{
  thread_control_block_t *temp = *head;
  *head = temp->next_task;
}

void delete_task_from_end(thread_control_block_t **head)
{
  thread_control_block_t *end = *head;
  thread_control_block_t *prev = NULL;

  while (end->next_task != NULL)
  {
    prev = end;
    end = end->next_task;
  }

  prev->next_task = NULL;
}

void delete_task(thread_control_block_t **head, thread_control_block_t *task)
{
  if (*head == task)
  {
    delete_task_from_beginning(head);
    return;
  }

  if (task->next_task == NULL)
  {
    delete_task_from_end(head);
    return;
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
}

uint32 ticks = 0;
void wait_ticks(uint32 amount)
{
  uint32 starting_tick = ticks;
  while (starting_tick + amount > ticks)
  {
  }
}

uint32 get_core_id()
{
  uint32 core_id;

  asm volatile (
    "mov $1, %%eax\n"
    "cpuid\n"
    "shr $24, %%ebx\n"
    "mov %%ebx, %0\n"
    : "=r"(core_id)
    :
    : "%eax", "%ebx"
  );

  return core_id;
}

uint32 schedule()
{
  ticks++;
  // current_task_TCB->status = READY;
  // thread_control_block_t *prev_task = current_task_TCB;
  // thread_control_block_t *current_task = prev_task->next_task;

  // // clean terminated tasks
  // thread_control_block_t *temp;
  // while (terminated_task_list != NULL)
  // {
  //   temp = terminated_task_list;
  //   terminated_task_list = terminated_task_list->next_task;
  //   delete_task(&first_task_TCB, temp);
  //   delete_task(&terminated_task_list, temp);
  //   free(temp->stack_start);
  //   free(temp);
    
  // }

  // // add prev_task to terminated tasks list if it's dead
  // if (prev_task != NULL && prev_task->status == DEAD)
  // {
  //   if (terminated_task_list != NULL)
  //   {
  //     thread_control_block_t *current = terminated_task_list;
  //     while (current->next_task != NULL)
  //     {
  //       current = current->next_task;
  //     }
  //   }
  //   else
  //   {
  //     terminated_task_list = prev_task;
  //   }
  // }

  // // change tasks
  // if (current_task == NULL)
  // {
  //   return first_task_TCB;
  // }
  // else
  // {
  //   return current_task;
  // }
}