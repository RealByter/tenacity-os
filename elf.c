#include "elf.h"
#include "user_interface.h"

uint8 elf_check_file(Elf32_Ehdr *hdr)
{
  if (!hdr)
  {
    return 0;
  }
  if (hdr->e_ident[EI_MAG0] != ELFMAG0)
  {
    printf("ELF Header EI_MAG0 incorrect.\n");
    return 0;
  }
  if (hdr->e_ident[EI_MAG1] != ELFMAG1)
  {
    printf("ELF Header EI_MAG1 incorrect.\n");
    return 0;
  }
  if (hdr->e_ident[EI_MAG2] != ELFMAG2)
  {
    printf("ELF Header EI_MAG2 incorrect.\n");
    return 0;
  }
  if (hdr->e_ident[EI_MAG3] != ELFMAG3)
  {
    printf("ELF Header EI_MAG3 incorrect.\n");
    return 0;
  }

  return 1;
}

uint8 elf_check_supported(Elf32_Ehdr *hdr)
{
  if (!elf_check_file(hdr))
  {
    printf("Invalid ELF File.\n");
    return 0;
  }
  if (hdr->e_ident[EI_CLASS] != ELFCLASS32)
  {
    printf("Unsupported ELF File Class.\n");
    return 0;
  }
  if (hdr->e_ident[EI_DATA] != ELFDATA2LSB)
  {
    printf("Unsupported ELF File byte order.\n");
    return 0;
  }
  if (hdr->e_machine != EM_386)
  {
    printf("Unsupported ELF File target.\n");
    return 0;
  }
  if (hdr->e_ident[EI_VERSION] != EV_CURRENT)
  {
    printf("Unsupported ELF File version.\n");
    return 0;
  }
  if (hdr->e_type != ET_REL && hdr->e_type != ET_EXEC)
  {
    printf("Unsupported ELF File type: %x.\n", hdr->e_type);
    return 0;
  }
  printf("type: %x\n", hdr->e_type);
  return 1;
}

void *elf_load_rel(Elf32_Ehdr *hdr)
{
  uint32 result;
  result = elf_load_stage1(hdr);
  if (result == ELF_RELOC_ERR)
  {
    printf("Unable to load ELF file.\n");
    return NULL;
  }
  result = elf_load_stage2(hdr);
  if (result == ELF_RELOC_ERR)
  {
    printf("Unable to load ELF file.\n");
    return NULL;
  }
  // TODO : Parse the program header (if present)
  return (void *)hdr->e_entry;
}

Elf32_Shdr *elf_sheader(Elf32_Ehdr *hdr)
{
  return (Elf32_Shdr *)((int)hdr + hdr->e_shoff);
}

Elf32_Shdr *elf_section(Elf32_Ehdr *hdr, uint32 i)
{
  return &elf_sheader(hdr)[i];
}

char *elf_str_table(Elf32_Ehdr *hdr)
{
  if (hdr->e_shstrndx == SHN_UNDEF)
  {
    return NULL;
  }
  return (char *)hdr + elf_section(hdr, hdr->e_shstrndx)->sh_offset;
}

char *elf_lookup_string(Elf32_Ehdr *hdr, int offset)
{
  char *strtab = elf_str_table(hdr);
  if (strtab == NULL)
  {
    return NULL;
  }
  return strtab + offset;
}