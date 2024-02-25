void process_entry()
{
  __asm__ __volatile__(
      "mov $0, %%eax\n"
      "int $0x80\n"

      "mov $8, %%eax\n"
      "int $0x80\n"
      :
      :
      : "%eax");
}