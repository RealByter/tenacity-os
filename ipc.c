#include "ipc.h"
#include "string.h"
#include "heap.h"
#include "spinlock.h"

#define MAX_MSGQS 10
msgq_t msgqs[MAX_MSGQS];
uint8 msgqs_lock = 0;
uint32 msgq_id = 0;

sint32 ipc_get_free_msgq()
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
  acquire_spinlock(&msgqs_lock);
  // Getting the msgq by key
  sint32 msgq_id = -1;
  for(uint32 i = 0; i < MAX_MSGQS; i++)
  {
    if(!strcmp(msgqs[i].key, key) && msgqs[i].used)
    {
      msgq_id = i;
      break;
    }
  }

  // Trying to get a free msgq
  if(msgq_id < 0)
  {
    sint32 msgq_id = ipc_get_free_msgq();
  }

  if (msgq_id < 0)
  {
    return IPC_RAN_OUT_OF_MSGQS;
  }

  msgqs[msgq_id].used = 1;
  strcpy(msgqs[msgq_id].key, key);
  release_spinlock(&msgqs_lock);
  msgqs[msgq_id].queue = NULL;
}

sint32 ipc_msgsnd(sint32 id, uint8 *data, sint32 size, uint32 type)
{
  if (id < 0 || id >= MAX_MSGQS)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  msgq_t *msgq = &msgqs[id];
  if (!msgq->used)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  msg_t *head = msgq->queue;

  // Creating the message
  msg_t *msg = malloc(sizeof(msg_t));
  msg->data = malloc(size);
  memcpy(msg->data, data, size);
  msg->type = type;
  msg->next = NULL;
  msg->size = size;

  // Adding the message to the queue
  acquire_spinlock(&msgq->lock);
  if (head = NULL)
  {
    msgq->queue = msg;
  }
  else
  {
    msg_t *current = head->next;
    while (current->next != NULL)
    {
      current = current->next;
    }
    current->next = msg;
  }
  release_spinlock(&msgq->lock);

  return size;
}

void ipc_remove_message(msg_t **head, msg_t *msg)
{
  if (*head == msg)
  {
    *head = msg->next;
  }
  else
  {
    msg_t *current = *head;
    msg_t *prev = NULL;

    while (current != msg)
    {
      prev = current;
      current = current->next;
    }

    prev->next = current->next;
  }

  free(msg->data);
  free(msg);
}

sint32 ipc_read_message(msg_t *msg, uint8 *buffer, sint32 size)
{
  if (msg->size >= size)
  {
    memcpy(buffer, msg->data, size);
    return size;
  }
  else
  {
    memcpy(buffer, msg->data, msg->size);
    memset(buffer + msg->size, 0x00, msg->size - size);
    return msg->size;
  }
}

sint32 ipc_msgrcv(sint32 id, uint8 *buffer, sint32 size, uint32 type)
{
  if (id < 0 || id >= MAX_MSGQS)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  msgq_t *msgq = &msgqs[id];
  if (!msgq->used)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  msg_t *msg = NULL;
  if (type == 0) // Get the first message no matter the type
  {
    while (msg == NULL)
    {
      if (!msgq->used)
      {
        return IPC_DELETED_WHILE_WAITING;
      }
      else
      {
        msg = msgq->queue;
      }
    }
  }

  if (type > 0) // Get the first message of a specific type
  {
    while (msg == NULL)
    {
      msg_t *current = msgq->queue;
      while (current != NULL)
      {
        if (current == type)
        {
          msg = current;
          break;
        }
        else if (!msgq->used)
        {
          return IPC_DELETED_WHILE_WAITING;
        }
        current = current->next;
      }
    }
  }

  if (type < 0) // Get the first message below or equal to the absolute value of the type
  {
    type *= -1; // Absolute value

    while (msg == NULL)
    {
      msg_t *current = msgq->queue;
      while (current <= type)
      {
        if (current == type)
        {
          msg = current;
          break;
        }
        else if (!msgq->used)
        {
          return IPC_DELETED_WHILE_WAITING;
        }
        current = current->next;
      }
    }
  }

  // Acquiring the message
  sint32 bytes_read = ipc_read_message(msg, buffer, size);
  acquire_spinlock(&msgq->lock);
  ipc_remove_message(&msgq->queue, msg);
  release_spinlock(&msgq->lock);

  return bytes_read;
}

void ipc_msgdel(sint32 id)
{
  if (id < 0 || id >= MAX_MSGQS)
  {
    return;
  }

  acquire_spinlock(&msgqs_lock);
  msgq_t *msgq = &msgqs[id];
  if (!msgq->used)
  {
    return;
  }
  msgq->used = 0;
  release_spinlock(&msgqs_lock);

  acquire_spinlock(&msgq->lock);
  while (msgq->queue != NULL)
  {
    ipc_remove_message(&msgq->queue, msgq->queue);
  }
  release_spinlock(&msgq->lock);
}