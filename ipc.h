#pragma once
#include "types.h"

#define MSGQ_KEY_LENGTH 10

#define IPC_INVALID_MSGQ_ID -1
#define IPC_RAN_OUT_OF_MSGQS -2
#define IPC_DELETED_WHILE_WAITING -3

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
  uint32 lock;
  msg_t* queue;
} msgq_t;

sint32 ipc_msgget(char key[MSGQ_KEY_LENGTH]);
sint32 ipc_msgsnd(sint32 id, uint8* data, sint32 size, uint32 type);
sint32 ipc_msgrcv(sint32 id, uint8* buffer, sint32 size, uint32 type);
void ipc_msgdel(sint32 id);
