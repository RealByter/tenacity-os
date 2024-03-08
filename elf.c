#include "elf.h"
#include "user_interface.h"
#define ELF_RELOC_ERR -1
#define SHN_ABS 0xfff1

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

void *elf_load_exec(Elf32_Ehdr *hdr)
{
  printf("phnum: %d, phentsz: %d, entry: %x\n", hdr->e_phnum, hdr->e_phentsize, hdr->e_entry);
  uint8 *data = (uint8 *)hdr;

  for (int i = 0; i < hdr->e_phnum; i++)
  {
    Elf32_Phdr *phdr = &data[hdr->e_phoff + i * hdr->e_phentsize];
    if (phdr->p_type == 1)
    {
      physical_addr block = pmm_alloc_block();
      vmm_map_page_with_flags(block, phdr->p_vaddr, PDE_PRESENT | PDE_WRITABLE, PTE_PRESENT | PTE_WRITABLE);
      memcpy(phdr->p_vaddr, data + phdr->p_offset, phdr->p_filesz);
    }
  }

  printf("offset: %x\n", hdr->e_shoff);
  for (int i = 0; i < hdr->e_shnum; i++)
  {
    Elf32_Shdr *shdr = &data[hdr->e_shoff + i * hdr->e_shentsize];
    printf("type: %x, addr:%x, size: %d\n", shdr->sh_type, shdr->sh_addr, shdr->sh_size);
    if(shdr->sh_addr == 0)
    {
      continue;
    }
    if (shdr->sh_type == SHT_PROGBITS)
    {
      memcpy(shdr->sh_addr, data + shdr->sh_offset, shdr->sh_size);
    }
    else if (shdr->sh_type == SHT_NOBITS)
    {
      memset(shdr->sh_addr, 0, shdr->sh_size);
    }
  }

  return hdr->e_entry;
}

void *elf_load_rel(Elf32_Ehdr *hdr)
{
  uint32 result;
  // result = elf_load_stage1(hdr);
  if (result == ELF_RELOC_ERR)
  {
    printf("Unable to load ELF file.\n");
    return NULL;
  }
  // result = elf_load_stage2(hdr);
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

Elf32_Shdr *elf_section(Elf32_Ehdr *hdr, sint32 i)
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

void *elf_lookup_symbol(const char *name)
{
  return NULL;
}

sint32 elf_get_symval(Elf32_Ehdr *hdr, sint32 table, uint32 i)
{
  if (table == SHN_UNDEF || i == SHN_UNDEF)
  {
    return 0;
  }
  Elf32_Shdr *symtab = elf_section(hdr, table);

  uint32 symtab_entries = symtab->sh_size / symtab->sh_entsize;
  if (i >= symtab_entries)
  {
    printf("Symbol Index out of Range (%d:%u).\n", table, i);
    return ELF_RELOC_ERR;
  }

  sint32 symaddr = (sint32)hdr + symtab->sh_offset;
  Elf32_Sym *symbol = &((Elf32_Sym *)symaddr)[i];

  if (symbol->st_shndx == SHN_UNDEF)
  {
    // External symbol, lookup value
    Elf32_Shdr *strtab = elf_section(hdr, symtab->sh_link);
    const char *name = (const char *)hdr + strtab->sh_offset + symbol->st_name;

    void *target = elf_lookup_symbol(name);

    if (target == NULL)
    {
      // Extern symbol not found
      if (ELF32_ST_BIND(symbol->st_info) & STB_WEAK)
      {
        // Weak symbol initialized as 0
        return 0;
      }
      else
      {
        printf("Undefined External Symbol : %s.\n", name);
        return ELF_RELOC_ERR;
      }
    }
    else
    {
      return (sint32)target;
    }
  }
  else if (symbol->st_shndx == SHN_ABS)
  {
    // Absolute symbol
    return symbol->st_value;
  }
  else
  {
    // Internally defined symbol
    Elf32_Shdr *target = elf_section(hdr, symbol->st_shndx);
    return (sint32)hdr + symbol->st_value + target->sh_offset;
  }
}