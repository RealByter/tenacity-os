#pragma once

#define NULL (void *)0
#define HEAP_SIZE 0x32000

typedef unsigned int uint32;
typedef int sint32;
typedef unsigned short uint16;
typedef short sint16;
typedef unsigned char uint8;
typedef char sint8;

void printf(char *str, uint32 argc, ...);

#define USED 1
#define FREE 0

typedef struct heap_block_metadata_t
{
  uint32 size;
  uint8 used;
} __attribute__((packed)) heap_block_metadata_t;

typedef struct heap_block_t
{
  heap_block_metadata_t metadata;
  struct heap_block_t *prev;
  struct heap_block_t *next;
  void *data; // data pointer
} __attribute__((packed)) heap_block_t;

void *brk(uint32 size);
heap_block_t *worst_fit(int size);
heap_block_t *allocate_new_block(uint32 size);
void *malloc(uint32 size);
void init_heap();

void suicide();

sint32 msgget(char* key);
sint32 msgsnd(sint32 id, uint8* data, sint32 size, uint32 type);
sint32 msgrcv(sint32 id, uint8* buffer, sint32 size, uint32 type);
void msgdel(sint32 id);