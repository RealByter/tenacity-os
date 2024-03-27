#include "common.h"
#include "string.h"

void receiver()
{
  // while(1)
  // {
    // printf("waiting for message\n", 0);
  // }
  sint32 id = msgget("key");
  printf("rid: %d\n", 1, id);
  msgsnd(id, "world", 6, 0);
  char buf[50];
  msgrcv(id, buf, 6, 0);
  msgdel(id);
  printf("in receiver recieved: %s\n", 1, buf);
  suicide();
}

void main()
{
  clone(receiver);
  char buf[50];
  while(1)
  {
    printf("Please enter your message: ", 0);
    memset(buf, 0, 50);
    scanf("%s", buf);
    if(!strcmp(buf, "exit"))
    {
      break;
    }
  }
  sint32 id = msgget("key");
  printf("mid: %d\n", 1, id);
  msgsnd(id, "hello", 6, 0);
  msgrcv(id, buf, 6, 0);
  msgdel(id);
  printf("in main received: %s\n", 1, buf);
  // char buf[50];
  // printf("Please enter: ", 0);
  // scanf("%s", buf);
  // printf("Your string is: %s\n", 1, buf);
  suicide();
}