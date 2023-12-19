#include "scheduler.h"
#include "frame_buffer.h"
#include "heap.h"
#include "idt.h"
#include "user_interface.h"

process_t* processes_list;
process_t* current_process;
process_t* idle_process;

void schedule(registers_t* context)
{
  process_t* prempted_process;
  current_process->context = *context;
  current_process->status = READY;

  while(1)
  {
    printf("herehello");
    process_t* prev_process = current_process;
    if(current_process->next != NULL)
    {
      printf("next");
      current_process = current_process->next;
    }
    else
    {
      printf("first");
      current_process = processes_list;
    }

    if(current_process != NULL && current_process->status == DEAD)
    {
      printf("deleted");
      delete_process(current_process);
      free(current_process);
    }
    else
    {
      printf("found");
      current_process->status = RUNNING;
      break;
    }
  }

  context->ds = current_process->context.ds;
  context->edi = current_process->context.edi;
  context->esi = current_process->context.esi;
  context->ebp = current_process->context.ebp;
  context->esp = current_process->context.esp;
  context->ebx = current_process->context.ebx;
  context->edx = current_process->context.edx;
  context->ecx = current_process->context.ecx;
  context->eax = current_process->context.eax;
  context->int_no = current_process->context.int_no;
  context->err_code = current_process->context.err_code;
  context->eip = current_process->context.eip;
  context->cs = current_process->context.cs;
  context->eflags = current_process->context.eflags;
  context->ss = current_process->context.ss;
  context->useresp = current_process->context.useresp;
}

void idle_main()
{
  while(1)
  {
    printf("hello");
    asm volatile("hlt");
  }
}

void initialize_idle_process()
{
  process_t* process = create_process(idle_main, 0);
  delete_process(process);
  idle_process = process;
}

process_t* create_process(void (*function)(void*), void* arg)
{
  process_t* process = malloc(sizeof(process_t));
  printf("creating");
  process->status = READY;
  process->context.eip = (uint32)process_execution_wrapper;
  process->context.esp = current_process->context.esp;
  uint32* stack_ptr = (uint32*)(process->context.esp);
  *(--stack_ptr) = (uint32)arg;
  *(--stack_ptr) = (uint32)function;
  process->context.eflags = 0x202;
  process->context.cs = KERNEL_CS;
  process->context.ss = KERNEL_SS;
  process->context.edi = 0;
  process->context.ebp = 0;

  append_process(process);

  return process;
}

void append_process(process_t* process)
{
  if(processes_list == NULL)
  {
    processes_list = process;
    return;
  }

  process_t* current = processes_list;

  while(current->next!= NULL)
  {
    current = current->next;
  }

  current->next = process;
}

void delete_first_process()
{
  if(processes_list == NULL)
  {
    return;
  }

  process_t* first = processes_list;
  processes_list = processes_list->next;
  first->next = NULL;

  if(first == processes_list)
  {
    processes_list = NULL;
  }
}

void delete_last_process()
{
  if(processes_list == NULL)
  {
    return;
  }

  process_t* current = processes_list;
  process_t* last = NULL;
  while(current->next!= NULL)
  {
    last  = current;
    current = current->next;
  }

  if(last != NULL)
  {
    last->next = NULL;
  }

  if(current == processes_list)
  {
    processes_list = NULL;
  }
}

void delete_process(process_t* process)
{
  if(process == processes_list)
  {
    delete_first_process();
    return;
  }

  if(process->next == NULL)
  {
    delete_last_process();
    return;
  }

  process_t* current = processes_list;
  while(current != NULL)
  {
    if(current->next == process)
      break;
    current = current->next;
  }

  if(current != NULL)
  {
    process_t* tmp = current->next;
    current->next = tmp->next;
    tmp->next = NULL;
  }
}

void process_execution_wrapper(void (*function)(void*), void* arg)
{
  printf("executing");
  function(arg);
  current_process->status = DEAD;
  while(1);
}