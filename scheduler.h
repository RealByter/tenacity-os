#include "types.h"
#include "isr.h"
#include "isr.h"

typedef enum {
  READY, 
  RUNNING,
  DEAD
} status_t;

typedef struct process_t {
  status_t status;
  registers_t context;
  struct process_t* next;
  void (*function)(void*);
  void* arg;
  void* stack;
} process_t;

void schedule(registers_t* context);
void initialize_idle_process();
process_t* create_process(void (*function)(void*), void* arg);
void process_execution_wrapper();
void append_process(process_t* process);
void delete_first_process();
void delete_last_process();
void delete_process(process_t* process);