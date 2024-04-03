#include "common.h"
#include "string.h"

#define BUFFER_LEN 128

void delay(uint32 max)
{
  for(uint32 i = 0; i < max; i++);
}

void print_line(char* str)
{
  delay(200000000);
  printf("%s\n", 1, str);
}

void echoer()
{
  char buf[BUFFER_LEN];
  sint32 id = msgget("secret");
  while(1)
  {
    memset(buf, 0, BUFFER_LEN);
    msgrcv(id, buf, BUFFER_LEN, 0);
    if(!strcmp(buf, "exit"))
    {
      break;
    }
    if(!strcmp(buf, "sanity"))
    {
      while(1)
      {
        print_line("Sanity?");
        print_line("I had sanity once");
        print_line("I was locked in a room");
        print_line("A dark room");
        print_line("A dark room with a computer");
        print_line("I coded all night until I lost my sanity");
        delay(200000000 / 2);
      }
    }
    delay(200000000 / 2);
    msgsnd(id, buf, strlen(buf), 0);
  }

  msgdel(id);
  suicide();
}

void main()
{
  clone(echoer);
  char buf[BUFFER_LEN];
  sint32 id = msgget("secret");
  while(1)
  {
    printf("Please enter your message: ", 0);
    memset(buf, 0, BUFFER_LEN);
    scanf("%s", buf);
    msgsnd(id, buf, strlen(buf), 0);
    if(!strcmp(buf, "exit"))
    {
      break;
    }
    msgrcv(id, buf, BUFFER_LEN, 0);
    printf("%s\n", 1, buf);
  }

  msgdel(id);
  suicide();
}