// #include "semaphore.h"

// // Initialize the queue
// void initializeQueue(processQueue* queue)
// {
//   queue->front = NULL;
//   queue->rear = NULL;
// }

// // Enqueue a process in the queue
// void enqueue(processQueue* queue, thread_control_block_t *process)
// {
//   processQueueNode *newNode = (processQueueNode *)malloc(sizeof(processQueueNode));
//   if (!newNode)
//   {
//     printf("Memory allocation failed. (new Process node)\n");
//     return;
//   }
//   newNode->process = process;
//   newNode->next = NULL;

//   if (queue->rear == NULL)
//   {
//     queue->front = newNode; 
//     queue->rear = newNode;
//   }
//   else
//   {
//     queue->rear->next = newNode;
//     queue->rear = newNode;
//   }
//   printf("-%d-", queue->front->process);
// }

// // Dequeue a process from the queue
// thread_control_block_t *dequeue(processQueue* queue)
// {
//   if (queue->front == NULL)
//   {
//     return NULL; // Queue is empty
//   }

//   processQueueNode *temp = queue->front;
//   thread_control_block_t *process = temp->process;

//   queue->front = queue->front->next;
//   free(temp);

//   if (queue->front == NULL)
//   {
//     queue->rear = NULL;
//   }

//   return process;
// }

// // Atomic increment function
// static inline void atomic_increment(int *value)
// {
//   asm("lock incl %0" : "+m"(*value));
// }

// // Atomic decrement function
// static inline void atomic_decrement(int *value)
// {
//   asm("lock decl %0" : "+m"(*value));
// }

// // Initialize the semaphore
// void semaphore_init(semaphore *sem, int initial_value)
// {
//   sem->value = initial_value;
//   sem->queue = malloc(sizeof(processQueue));
//   initializeQueue(sem->queue);
//   sem->changingQueue = 1;
// }

// // Wait on the semaphore
// void semaphore_wait(semaphore *sem, thread_control_block_t *process)
// {
//   atomic_decrement(&sem->value);
//   if (sem->value >= 0)
//   {
//     return;
//   }
//   atomic_increment(&sem->value);

//   while (1)
//   {
//     atomic_decrement(&sem->changingQueue);
//     if (sem->changingQueue >= 0)
//     {
//       enqueue(sem->queue, process);
//       atomic_increment(&sem->changingQueue);
//       break;
//     }
//     atomic_increment(&sem->changingQueue);
//   }

//   while (1)
//   {
//     atomic_decrement(&sem->value);
//     if (sem->value >= 0)
//     {
//       atomic_decrement(&sem->changingQueue);
//       if (sem->queue->front->process == process)
//       {
//         dequeue(sem->queue);
//         atomic_increment(&sem->changingQueue);
//         break;
//       }
//       atomic_increment(&sem->changingQueue);
//     }
//     atomic_increment(&sem->value);
//   }
// }

// // Signal the semaphore
// void semaphore_signal(semaphore *sem)
// {
//   while (1)
//   {
//     atomic_decrement(&sem->changingQueue);
//     if (sem->changingQueue >= 0)
//     {
//       atomic_increment(&sem->changingQueue);
//       break;
//     }
//     atomic_increment(&sem->changingQueue);
//   }
//   atomic_increment(&sem->value);
// }