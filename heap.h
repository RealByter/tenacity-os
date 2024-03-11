#ifndef INCLUDE_HEAP_H
#define INCLUDE_HEAP_H

#pragma once
#include "types.h"

#define FALSE 0
#define TRUE !FALSE

typedef struct heap_block_metadata_t
{
  uint32 size;
  uint8 used;
} __attribute__((packed)) heap_block_metadata_t;

// a singly linked list heap block
typedef struct heap_block_t
{
  heap_block_metadata_t metadata;
  struct heap_block_t *prev;
  struct heap_block_t *next;
  void *data; // data pointer
} __attribute__((packed)) heap_block_t;

void init_heap();
void *brk(uint32 size);
void *malloc(uint32 sizeInBytes);
void free(void *addr);
void heap_print_blocks();
uint32 heap_test_lock();
void heap_acquire_lock();
void heap_release_lock();

#endif /* INCLUDE_HEAP_H */