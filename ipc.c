#include "ipc.h"
#include "string.h"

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

sint32 msgget(char key[MSGQ_KEY_LENGTH])
{
  sint32 msgq_id = ipc_get_msgq(0);
  if(msgq_id < 0)
  {
    return IPC_RAN_OUT_OF_MSGQS;
  }

  msgqs[msgq_id].used = 1;
  strcpy(msgqs[msgq_id].key, key);
}