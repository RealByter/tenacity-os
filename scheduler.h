#pragma once
#include "types.h"
#include "paging.h"
#include "vmm.h"

#define HIGH_PRIORITY 1
#define LOW_PRIORITY 0

#define BSP_ID 0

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
  void *kernel_stack;
  void *user_stack; // only used for user processes
  process_t* parent;

  void *initial_kernel_stack;
  void *initial_user_stack; // only used for user processes

  uint32 initial_priority;
  uint32 priority;
  status_t status;
  uint32 pid;
  struct thread_t *next;
  struct thread_t *next_thread;
} __attribute__((packed)) thread_t;

typedef struct process_t
{
  physical_addr page_directory_physical;
  process_space_t type;
  uint32 ppid;
  page_directory_t* page_directory;
  thread_t* threads;
  uint32 thread_count;
} __attribute__((packed)) process_t;

extern thread_t** current_threads;

void initialize_multithreading();
void create_kernel_task(uint8 priority, void (*start_function)(void), uint32 argc, ...);
process_t* schedule();
extern uint32 get_core_id();
void wait_ticks(uint32 amount);
void cleanup_terminated_threads();
uint32 create_process(char *process_name);
uint32 create_task(void *function, uint8 priority, uint32 argc, ...);
void terminate_process();
void execute_process(sint32 pid);
void create_thread(void* entry_point);
