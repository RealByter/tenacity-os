void suicide()
{
  asm volatile(
      "mov $8, %%eax\n\t"
      "int $0x80\n\t"
      :
      :
      : "%eax");
}

void main()
{
  char *hello_world = "Hello, World!\n";
  for (int i = 0; i < 10000; i++)
  {
    asm volatile(
        "push %0\n\t"
        "mov $0, %%eax\n\t"
        "int $0x80\n\t"
        "pop %%ebx\n\t"
        :
        : "r"(hello_world)
        : "%eax", "%ebx");
  }
  suicide();
}
