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
  init_heap();
  clone(print_world);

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
