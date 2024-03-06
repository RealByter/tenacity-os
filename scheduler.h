#pragma once
#include "types.h"
#include "paging.h"
#include "vmm.h"

#define HIGH_PRIORITY 1
#define LOW_PRIORITY 0

#define NUM_OF_CORES 2
#define BSP_ID 0

#define MAX_THREADS 10
#define MAX_PROCESSES 10
#define PROCESS_INVALID_ID -1

typedef enum
{
  READY,
  RUNNING,
  DEAD
} status_t;

typedef enum
{
  KERNEL_SPACE,
  USER_SPACE
} process_space_t;

typedef struct trap_frame_t
{
  uint32 esp;
  uint32 ebp;
  uint32 eip;
  uint32 edi;
  uint32 esi;
  uint32 eax;
  uint32 ebx;
  uint32 ecx;
  uint32 edx;
  uint32 flags;
} trap_frame_t;

typedef struct process_t process_t;

typedef struct thread_t
{
  // registers_t *frame;
  process_t *parent;
  void *initial_stack;
  void *kernel_stack;
  // void *stack_limit;
  uint32 priority;
  uint32 state;
  // uint32 image_base;
  // uint32 image_size;
} thread_t;

typedef struct process_t
{
  void *kernel_stack;
  void *user_stack; // only used for user processes
  physical_addr page_directory_physical;

  void *initial_kernel_stack;
  void *initial_user_stack; // only used for user processes

  process_space_t type;
  uint32 priority;
  status_t status;
  uint32 id;
  struct process_t *next;
  page_directory_t* page_directory;
  // uint32 thread_count;
  // thread_t threads[MAX_THREADS];
} process_t;

typedef struct thread_control_block_t
{
  uint32 kernel_top_stack;
  uint32 virtual_address_space;
  status_t status;
  uint32 stack_start;
  struct thread_control_block_t *next_task;
  PageTable *page_table;
  uint32 priority;
  uint32 id;
} __attribute__((packed)) thread_control_block_t;

typedef struct IPI_data
{
  enum
  {
    IPI_SWITCH_TASK,
    IPI_OTHER
  } type;
  void *data;
  uint8 done;
} __attribute__((packed)) IPI_data;

extern thread_control_block_t *current_tasks_TCB[NUM_OF_CORES];
extern IPI_data ipi_buffer[NUM_OF_CORES];
extern process_t* current_process;

void initialize_multiprocessing();
void create_kernel_task(uint8 priority, void (*start_function)(void), uint32 argc, ...);
uint32 schedule();
extern uint32 get_core_id();
void wait_ticks(uint32 amount);
uint32 create_process(char *process_name);
uint32 create_kernel_process(void *function, uint8 priority, uint32 argc, ...);
void execute_process();
void terminate_process();
