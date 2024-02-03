#include "types.h"
#include "paging.h"

#define HIGH_PRIORITY 1
#define LOW_PRIORITY 0

#define NUM_OF_CORES 2
#define BSP_ID 0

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
  uint32 priority;
  uint32 id;
} __attribute__((packed)) thread_control_block_t;

typedef struct IPI_data {
  enum {IPI_SWITCH_TASK, IPI_OTHER} type;
  void* data;
  uint8 done;
} __attribute__((packed)) IPI_data;

extern thread_control_block_t *current_tasks_TCB[NUM_OF_CORES];
extern IPI_data ipi_buffer[NUM_OF_CORES];

void initialize_multitasking();
void create_kernel_task(uint8 priority, void (*start_function)(void), uint32 argc, ...);
extern void switch_to_task(thread_control_block_t* next_thread);
uint32 schedule();
extern uint32 get_core_id();
void wait_ticks(uint32 amount);
