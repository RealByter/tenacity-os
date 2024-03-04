void main()
{
  asm volatile(
      "mov $0, %%eax\n"
      "int $0x80\n"

      "mov $8, %%eax\n"
      "int $0x80\n"
      :
      :
      : "%eax");
}