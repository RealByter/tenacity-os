// #ifndef INCLUDE_SEMAPHORE_H
// #define INCLUDE_SEMAPHORE_H

// #pragma once
// #include "heap.h"
// #include "scheduler.h"

// // process Queue node structure
// typedef struct processQueueNode {
//     thread_control_block_t* process;
//     struct processQueueNode* next;
// } processQueueNode;

// // process Queue structure
// typedef struct {
//     processQueueNode* front;
//     processQueueNode* rear;
// } processQueue;

// typedef struct {
//     int value;
//     int changingQueue;
//     processQueue* queue;
// } semaphore;


// void initializeQueue(processQueue* queue);
// void enqueue(processQueue* queue, thread_control_block_t* process);
// thread_control_block_t* dequeue(processQueue* queue);

// static inline void atomic_increment(int *value);
// static inline void atomic_decrement(int *value);

// void semaphore_init(semaphore *sem, int initial_value);
// void semaphore_wait(semaphore *sem, thread_control_block_t *process);
// void semaphore_signal(semaphore *sem);

// #endif /* INCLUDE_SEMAPHORE_H */