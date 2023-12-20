typedef struct thread_control_block_t
{
  void* kernel_top_stack;
  void* virtual_address_space;
  struct thread_control_block_t* next_task;
} __attribute__((packed)) thread_control_block_t;

