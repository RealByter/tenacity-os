#include "common.h"

void print_world()
{
  for(int i = 0; i < 500; i++)
  {
    printf("World\n", 0);
  }
  suicide();
}

void main()
{
  // char *hello_world = "Hello, World! %d\n";
  // printf("end of program: %x\n", 1, &_PROG_END_);
  // printf("initiating\n", 0);
  init_heap();
  asm volatile("push %0\n\t"
                "mov $13, %%eax\n\t"
                "int $0x80\n\t"
                "add $4, %%esp" : : "r"(print_world) : "%eax", "%esp");
  // printf("done initiating\n", 0);
  // char* str = "hello world\n";
  char *str = malloc(7);
  str[0] = 'H';
  str[1] = 'e';
  str[2] = 'l';
  str[3] = 'l';
  str[4] = 'o';
  str[5] = '\n';
  str[6] = 0;
  for (int i = 0; i < 1000; i++)
  {
    printf(str, 0);
  }
  suicide();
}
