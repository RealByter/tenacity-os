#include "ipc.h"
#include "string.h"
#include "heap.h"

#define MAX_MSGQS 10
msgq_t msgqs[MAX_MSGQS];
uint32 msgq_id = 0;

sint32 ipc_get_msgq(uint32 id)
{
  for (uint32 i = 0; i < MAX_MSGQS; i++)
  {
    if (!msgqs[i].used)
    {
      return i;
    }
  }
  return -1;
}

sint32 ipc_msgget(char key[MSGQ_KEY_LENGTH])
{
  sint32 msgq_id = ipc_get_msgq(0);
  if(msgq_id < 0)
  {
    return IPC_RAN_OUT_OF_MSGQS;
  }

  msgqs[msgq_id].used = 1;
  strcpy(msgqs[msgq_id].key, key);
  msgqs[msgq_id].queue = NULL;
}

sint32 ipc_msgsnd(sint32 id, uint8* data, sint32 size, uint32 type)
{
  if(id < 0 || id >= MAX_MSGQS)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  msgq_t* msgq = &msgqs[id];
  if(!msgq->used)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  msg_t* head = msgq->queue;

  // Creating the message
  msg_t* msg = malloc(sizeof(msg_t));
  msg->data = malloc(size);
  memcpy(msg->data, data, size);
  msg->type = type;
  msg->next = NULL;
  msg->size = size;

  // Adding the message to the queue
  if(head = NULL)
  {
    msgq->queue = msg;
  }
  else
  {
    msg_t* current = head->next;
    while(current->next != NULL)
    {
      current = current->next;
    }
    current->next = msg;
  }

  return size;
}