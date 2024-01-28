#ifndef INCLUDE_SEMAPHORE_H
#define INCLUDE_SEMAPHORE_H

#pragma once
#include "heap.h"

typedef struct {
    int value;
    int changingQueue;
    processQueue queue;
} semaphore;

// process Queue node structure
typedef struct processQueueNode {
    Process* process;
    struct processQueueNode* next;
} processQueueNode;

// process Queue structure
typedef struct {
    processQueueNode* front;
    processQueueNode* rear;
} processQueue;

void initializeQueue(processQueue* queue);
void enqueue(processQueue* queue, Process* process);
Process* dequeue(processQueue* queue);

static inline void atomic_increment(int *value);
static inline void atomic_decrement(int *value);

void semaphore_init(semaphore *sem, int initial_value);
void semaphore_wait(semaphore *sem);
void semaphore_signal(semaphore *sem);

#endif /* INCLUDE_SEMAPHORE_H */