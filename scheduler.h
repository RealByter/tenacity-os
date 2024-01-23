#include "types.h"
#include "paging.h"

#define HIGH_PRIORITY
#define LOW_PRIORITY

typedef enum {
    READY,
    RUNNING,
    DEAD
} status_t;

typedef struct thread_control_block_t
{
  uint32 kernel_top_stack;
  uint32 virtual_address_space;
  status_t status;
  uint32 stack_start;
  struct thread_control_block_t* next_task;
  PageTable* page_table;
} __attribute__((packed)) thread_control_block_t;

extern thread_control_block_t* current_task_TCB;

void initialize_multitasking();
void create_kernel_task(uint8 high_priority, void (*start_function)(void), uint32 argc, ...);
extern void switch_to_task(thread_control_block_t* next_thread);
uint32 schedule();
void yield();
void wait_ticks(uint32 amount);
