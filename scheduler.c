#include "scheduler.h"
#include "frame_buffer.h"
#include "heap.h"
#include "idt.h"
#include "user_interface.h"

process_t *processes_list;
process_t *current_process;
process_t *idle_process;

uint8 creating = 0;

void print_context(registers_t context)
{
  printf("ds: %d, ", context.ds);
  printf("eax: %d, ", context.eax);
  printf("ebx: %d, ", context.ebx);
  printf("ecx: %d, ", context.ecx);
  printf("edx: %d, ", context.edx);
  printf("edi: %d, ", context.edi);
  printf("cs: %d, ", context.cs);
  printf("eflags: %d, ", context.eflags);
  printf("eip: %d, ", context.eip);
  printf("error_code: %d, ", context.err_code);
  printf("esi: %d, ", context.esi);
  printf("int_no: %d, ", context.int_no);
  printf("ss: %d, ", context.ss);
  printf("useresp: %d, ", context.useresp);
  printf("ebp: %d, ", context.ebp);
  printf("esp: %d.\n", context.esp);
}

void schedule(registers_t *context)
{
  if (creating)
  {
    return;
  }
  // printf("initial:\n");
  // print_context(*context);
  if (current_process == NULL)
  {
    // printf("new: \n");
    current_process = malloc(sizeof(process_t));
    // printf("\n%d, %d\n", current_process, current_process->status);
    // print_context(current_process->context);
    processes_list = current_process;
  }
  printf("\nprevious:\n");
  print_context(*context);
  current_process->context = *context;
  current_process->status = READY;

  // process_t* current = processes_list;
  // int i = 0;
  // while(current != NULL)
  // {
  //   printf("\ni=%d:\n", i);
  //   print_context(current->context);
  //   current = current->next;
  //   i++;
  // }

  while (1)
  {
    // printf("here");
    process_t *prev_process = current_process;
    if (current_process->next != NULL)
    {
      // printf("next");
      current_process = current_process->next;
    }
    else
    {
      // printf("first");
      current_process = processes_list;
    }

    if (current_process != NULL && current_process->status == DEAD)
    {
      // printf("delete");
      delete_process(current_process);
      free(current_process->stack);
      free(current_process);
    }
    else
    {
      // printf("found");
      current_process->status = RUNNING;
      break;
    }
  }

  // context->ds = current_process->context.ds;
  // context->edi = current_process->context.edi;
  // context->esi = current_process->context.esi;
  // context->ebp = current_process->context.ebp;
  // context->esp = current_process->context.esp;
  // context->ebx = current_process->context.ebx;
  // context->edx = current_process->context.edx;
  // context->ecx = current_process->context.ecx;
  // context->eax = current_process->context.eax;
  // context->int_no = current_process->context.int_no;
  // context->err_code = current_process->context.err_code;
  // context->eip = current_process->context.eip;
  // context->cs = current_process->context.cs;
  // context->eflags = current_process->context.eflags;
  // context->ss = current_process->context.ss;
  // context->useresp = current_process->context.useresp;
  // printf("\n previous: \n");
  // print_context(*context);
  // printf("\n next: \n");
  // print_context(current_process->context);
  // char c;
  // printf("new:\n");
  // print_context(current_process->context);
  // scanf("%c", &c);
  printf("new:\n");
  print_context(current_process->context);
  *context = current_process->context;
}

void idle_main()
{
  while (1)
  {
    printf("hello");
    asm volatile("hlt");
  }
}

void initialize_idle_process()
{
  process_t *process = create_process(idle_main, 0);
  delete_process(process);
  idle_process = process;
}

process_t *create_process(void (*function)(void *), void *arg)
{
  creating = 1;
  process_t *process = malloc(sizeof(process_t));
  process->status = READY;
  process->context.eip = (uint32)process_execution_wrapper;

  // process->context.ss = malloc(512);
  process->context.eflags = 0x202;
  process->context.cs = current_process->context.cs;
  process->context.ss = current_process->context.ss;
  process->context.ds = current_process->context.ds;
  process->context.edi = 0;
  process->context.esi = 0;
  process->context.ebp = 0;
  process->context.ebx = 0;
  process->context.edx = 0;
  process->context.ecx = 0;
  process->context.eax = 0;
  process->stack = malloc(512);
  process->context.esp = (uint32)process->stack + 512 - 1;
  process->context.esp = process->context.esp;

  if (current_process == NULL || current_process == idle_process)
  {
    current_process = process;
    processes_list = process;
  }

  append_process(process);

  process_t *current = processes_list;
  while (current)
  {
    print_context(current->context);
    current = current->next;
  }
  // while(1);
  creating = 0;
  return process;
}

void append_process(process_t *process)
{
  if (processes_list == NULL)
  {
    processes_list = process;
    return;
  }

  process_t *current = processes_list;

  while (current->next != NULL)
  {
    current = current->next;
  }

  current->next = process;
}

void delete_first_process()
{
  if (processes_list == NULL)
  {
    return;
  }

  process_t *first = processes_list;
  processes_list = processes_list->next;
  first->next = NULL;

  if (first == processes_list)
  {
    processes_list = NULL;
  }
}

void delete_last_process()
{
  if (processes_list == NULL)
  {
    return;
  }

  process_t *current = processes_list;
  process_t *last = NULL;
  while (current->next != NULL)
  {
    last = current;
    current = current->next;
  }

  if (last != NULL)
  {
    last->next = NULL;
  }

  if (current == processes_list)
  {
    processes_list = NULL;
  }
}

void delete_process(process_t *process)
{
  if (process == processes_list)
  {
    delete_first_process();
    return;
  }

  if (process->next == NULL)
  {
    delete_last_process();
    return;
  }

  process_t *current = processes_list;
  while (current != NULL)
  {
    if (current->next == process)
      break;
    current = current->next;
  }

  if (current != NULL)
  {
    process_t *tmp = current->next;
    current->next = tmp->next;
    tmp->next = NULL;
  }
}

void process_execution_wrapper()
{
  // function(arg);
  // printf("executing");
  current_process->status = DEAD;
  while (1)
  {
    printf("executing");
  }
}