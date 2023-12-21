#include "scheduler.h"
#include "heap.h"

thread_control_block_t *first_task_TCB = 0;
thread_control_block_t *current_task_TCB = 0;

void task_start_up_function(void (*function)(void))
{
  function();
}

void initialize_multitasking()
{
  current_task_TCB = (thread_control_block_t *)malloc(sizeof(thread_control_block_t));
  first_task_TCB = current_task_TCB;

  current_task_TCB->kernel_top_stack = NULL;
  current_task_TCB->virtual_address_space = NULL; // irrelavent for now
  current_task_TCB->next_task = NULL;
}

void create_kernel_task(void (*start_function)(void))
{
  thread_control_block_t *new_task = (thread_control_block_t *)malloc(sizeof(thread_control_block_t));

  uint8 *stack = (uint8 *)malloc(512);

  new_task->kernel_top_stack = (uint32)(stack + 512);
  new_task->virtual_address_space = NULL; // irrelavent for now
  new_task->next_task = NULL;

  uint32 *stack_top = (uint32 *)(new_task->kernel_top_stack);
  *(--stack_top) = (uint32)start_function;
  *(--stack_top) = 0; // need to figure out why putting a zero here works (guess: this is where the eip gets pushed)
  *(--stack_top) = (uint32)task_start_up_function;
  *(--stack_top) = 0;
  *(--stack_top) = 0;
  *(--stack_top) = 0;
  *(--stack_top) = 0;

  new_task->kernel_top_stack = (uint32)stack_top;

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