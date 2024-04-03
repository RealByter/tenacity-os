#include "ipc.h"
#include "string.h"
#include "heap.h"
#include "spinlock.h"
#include "scheduler.h"
#include "user_interface.h"

#define MAX_MSGQS 10
msgq_t msgqs[MAX_MSGQS];
uint8 msgqs_lock = 0;
uint32 msgq_id = 0;
uint8 ipc_debug_mode = 0;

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
  for (uint32 i = 0; i < MAX_MSGQS; i++)
  {
    if (!strcmp(msgqs[i].key, key) && msgqs[i].used)
    {
      msgq_id = i;
      break;
    }
  }

  // Trying to get a free msgq
  if (msgq_id < 0)
  {
    msgq_id = ipc_get_free_msgq();
  }

  if (msgq_id < 0)
  {
    release_spinlock(&msgqs_lock);
    return IPC_RAN_OUT_OF_MSGQS;
  }

  if (!msgqs[msgq_id].used) // meaning not initiated yet
  {
    msgqs[msgq_id].used = 1;
    strcpy(msgqs[msgq_id].key, key);
    msgqs[msgq_id].queue = NULL;
    msgqs[msgq_id].pids[0] = current_threads[get_core_id()]->pid;
  }
  else
  {
    uint8 assigned = 0;
    for (uint32 i = 0; i < MAX_MSGQ_USERS; i++)
    {
      if (msgqs[msgq_id].pids[i] == NULL)
      {
        msgqs[msgq_id].pids[i] = current_threads[get_core_id()]->pid;
        assigned = 1;
        break;
      }
    }
    if (!assigned)
    {
      release_spinlock(&msgqs_lock);
      return IPC_MSGQ_USERS_FULL;
    }
  }
  release_spinlock(&msgqs_lock);
  if (ipc_debug_mode)
  {
    printf_acquire_lock();
    printf("Got queue with key: %s, in: %d\n", key, current_threads[get_core_id()]->pid);
    printf_release_lock();
  }
  return msgq_id;
}

sint32 ipc_msgsnd(sint32 id, uint8 *data, sint32 size, uint32 type)
{
  if (id < 0 || id >= MAX_MSGQS)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  if (!msgqs[id].used)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  uint8 allowed = 0;
  for (uint32 i = 0; i < MAX_MSGQ_USERS; i++)
  {
    if (msgqs[id].pids[i] == current_threads[get_core_id()]->pid)
    {
      allowed = 1;
      break;
    }
  }

  if (!allowed)
  {
    return IPC_NO_PERMISSIONS;
  }

  // Creating the message
  heap_acquire_lock();
  msg_t *msg = malloc(sizeof(msg_t));
  msg->data = malloc(size);
  heap_release_lock();
  memcpy(msg->data, data, size);
  msg->type = type;
  msg->size = size;
  msg->sender_pid = current_threads[get_core_id()]->pid;
  msg->next = NULL;

  // Adding the message to the queue
  acquire_spinlock(&(msgqs[id].lock));
  if (msgqs[id].queue == NULL)
  {
    msgqs[id].queue = msg;
  }
  else
  {
    msg_t *current = msgqs[id].queue;
    while (current->next != NULL)
    {
      current = current->next;
    }
    current->next = msg;
  }
  release_spinlock(&(msgqs[id].lock));

  if (ipc_debug_mode)
  {
    printf_acquire_lock();
    printf("Sent message: %s in: %d. to queue with key: %s\n", data, msg->sender_pid, msgqs[id].key);
    printf_release_lock();
  }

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

  heap_acquire_lock();
  free(msg->data);
  free(msg);
  heap_release_lock();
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
    memset(buffer + msg->size, 0x00, size - msg->size);
    return msg->size;
  }
}

sint32 ipc_msgrcv(sint32 id, uint8 *buffer, sint32 size, uint32 type)
{
  if (id < 0 || id >= MAX_MSGQS)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  if (!msgqs[id].used)
  {
    return IPC_INVALID_MSGQ_ID;
  }

  uint8 allowed = 0;
  for (uint32 i = 0; i < MAX_MSGQ_USERS; i++)
  {
    if (msgqs[id].pids[i] == current_threads[get_core_id()]->pid)
    {
      allowed = 1;
      break;
    }
  }

  if (!allowed)
  {
    return IPC_NO_PERMISSIONS;
  }

  msg_t *msg = NULL;
  if (type == 0) // Get the first message no matter the type
  {
    while (msg == NULL)
    {
      msg_t *current = msgqs[id].queue;
      while (current != NULL)
      {
        if (current->sender_pid != current_threads[get_core_id()]->pid)
        {
          msg = current;
          break;
        }
        current = current->next;
      }
    }
  }

  if (type > 0) // Get the first message of a specific type
  {
    while (msg == NULL)
    {
      msg_t *current = msgqs[id].queue;
      while (current != NULL)
      {
        if (current->type == type && current->sender_pid != current_threads[get_core_id()]->pid)
        {
          msg = current;
          break;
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
      msg_t *current = msgqs[id].queue;
      while (current != NULL)
      {
        if (current->type <= type && current->sender_pid != current_threads[get_core_id()]->pid)
        {
          msg = current;
          break;
        }
        current = current->next;
      }
    }
  }

  // Acquiring the message
  sint32 bytes_read = ipc_read_message(msg, buffer, size);
  if (ipc_debug_mode)
  {
    printf_acquire_lock();
    printf("Received message: %s from: %d, in: %d. from queue with key: %s\n", buffer, msg->sender_pid, current_threads[get_core_id()]->pid, msgqs[id].key);
    printf_release_lock();
  }
  acquire_spinlock(&(msgqs[id].lock));
  ipc_remove_message(&(msgqs[id].queue), msg);
  release_spinlock(&(msgqs[id].lock));
  return bytes_read;
}

void ipc_msgdel(sint32 id)
{
  if (id < 0 || id >= MAX_MSGQS)
  {
    return;
  }

  acquire_spinlock(&msgqs_lock);
  if (!msgqs[id].used) // if it's already unused there's no need to do anything
  {
    release_spinlock(&msgqs_lock);
    return;
  }

  uint8 still_used = 0;
  for (uint32 i = 0; i < MAX_MSGQ_USERS; i++) // check if there are remaining processes that use this msgq after removing the current one
  {
    if (msgqs[id].pids[i] == current_threads[get_core_id()]->pid)
    {
      msgqs[id].pids[i] = 0;
    }
    if (!msgqs[id].pids[i])
    {
      still_used = 1;
      break;
    }
  }

  if (ipc_debug_mode)
  {
    printf_acquire_lock();
    printf("Released queue with key: %s\n", msgqs[id].key);
    printf_release_lock();
  }

  if (still_used)
  {
    release_spinlock(&msgqs_lock);
    return;
  }
  msgqs[id].used = 0;
  release_spinlock(&msgqs_lock);

  // delete remaining messages
  acquire_spinlock(&(msgqs[id].lock));
  while (msgqs[id].queue != NULL)
  {
    ipc_remove_message(&(msgqs[id].queue), msgqs[id].queue);
  }
  release_spinlock(&(msgqs[id].lock));
}

void ipc_toggle_debug(uint8 enable)
{
  ipc_debug_mode = enable;
}