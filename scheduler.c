#include "scheduler.h"
#include "frame_buffer.h"
#include "heap.h";

process_t* processes_list;
process_t* current_process;

void schedule(registers_t* context)
{
  // process_t* prempted_process;
  // current_process->context = *context;
  // current_process->status = READY;

  // while() 
  // {
  //   process_t* prev_process = current_process;
  //   if(current_process->next != NULL) 
  //   {
  //     current_process = current_process->next;
  //   }
  //   else 
  //   {
  //     current_process = processes_list;
  //   }

  //   if(current_process != NULL && current_process->STATUS == DEAD)
  //   {
  //     if(prev_process != NULL)
  //     {
  //       prev_process->next = current_process->next;
  //     }
  //     else 
  //     {
  //       processes_list = current_process->next;
  //     }

  //     free(current_process);
  //   }
  //   else 
  //   {
  //     current_process->status = RUNNING;
  //     break;
  //   }
  // }

  // *context = current_process->context;
}

process_t* create_process(void (*function)(void*), void* arg)
{
  process_t* process = malloc(sizeof(process_t));

  process->status = READY;
  process->context.ss = current_process->context.ss;
  process->context.esp = current_process->context.esp;
  process->context.eflags = 0x202;
  process->context.cs = current_process->context.cs;
  // process->context.iret_eip
  // process->context
}

void append_process(process_t* process)
{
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