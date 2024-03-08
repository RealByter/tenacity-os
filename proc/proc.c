void main()
{
  int i = 0;
  while (1)
  {
    for (; i < 10000; i++)
      ;
    asm volatile(
        "mov $0, %%eax\n"
        "int $0x80\n"

        // "mov $8, %%eax\n"
        // "int $0x80\n"
        :
        :
        : "%eax");
  }
}