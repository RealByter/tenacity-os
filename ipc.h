#pragma once
#include "types.h"

#define MSGQ_KEY_LENGTH 10

#define IPC_RAN_OUT_OF_MSGQS -1

typedef struct msg_t 
{
  uint32 type;
  uint8* data;
  uint32 size;
  struct msg_t* next;
} msg_t;

typedef struct 
{
  char key[MSGQ_KEY_LENGTH];
  uint8 used;
  msg_t* queue;
} msgq_t;

sint32 msgget(char key[MSGQ_KEY_LENGTH]);
sint32 msgsnd(sint32 id, uint8* data, sint32 size, uint32 type);
sint32 msgrcv(sint32 id, uint8* buffer, sint32 size, uint32 type);
sint32 msgdel(sint32 id);
