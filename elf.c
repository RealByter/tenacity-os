#include "elf.h"
#include "user_interface.h"
#include "vfs.h"
#include "heap.h"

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
  return 1;
}

void *elf_load_exec(Elf32_Ehdr *hdr, sint32 fd)
{
  for (int i = 0; i < hdr->e_phnum; i++)
  {
    heap_acquire_lock();
    Elf32_Phdr *phdr = malloc(hdr->e_phentsize);
    heap_release_lock();
    vfs_seek_file(fd, hdr->e_phoff + i * hdr->e_phentsize, FS_SEEK_SET);
    vfs_read_file(fd, phdr, hdr->e_phentsize);
    printf("phdr%d: %x, %x, %x\n", i, phdr->p_offset, phdr->p_filesz, phdr->p_vaddr);
    if (phdr->p_type == 1)
    {
      physical_addr block = pmm_alloc_block();
      vmm_map_page(block, phdr->p_vaddr);
      heap_acquire_lock();
      uint8* data = malloc(phdr->p_filesz);
      heap_release_lock();
      vfs_seek_file(fd, phdr->p_offset, FS_SEEK_SET);
      vfs_read_file(fd, data, phdr->p_filesz);
      memcpy(phdr->p_vaddr, data, phdr->p_filesz);
      memset(phdr->p_vaddr + phdr->p_filesz, 0x00, phdr->p_memsz - phdr->p_filesz);
      heap_acquire_lock();
      free(data);
      heap_release_lock();
    }
    heap_acquire_lock();
    free(phdr);
    heap_release_lock();
  }

  for (int i = 0; i < hdr->e_shnum; i++)
  {
    heap_acquire_lock();
    Elf32_Shdr *shdr = malloc(hdr->e_shentsize);
    heap_release_lock();
    vfs_seek_file(fd, hdr->e_shoff + i * hdr->e_shentsize, FS_SEEK_SET);
    vfs_read_file(fd, shdr, hdr->e_shentsize);
    if(shdr->sh_addr == 0)
    {
      heap_acquire_lock();
      free(shdr);
      heap_release_lock();
      continue;
    }
    if (shdr->sh_type == SHT_PROGBITS)
    {
      heap_acquire_lock();
      uint8* data = malloc(shdr->sh_size);
      heap_release_lock();
      vfs_seek_file(fd, shdr->sh_offset, FS_SEEK_SET);
      vfs_read_file(fd, data, shdr->sh_size);
      memcpy(shdr->sh_addr, data, shdr->sh_size);
      heap_acquire_lock();
      free(data);
      heap_release_lock();
    }
    else if (shdr->sh_type == SHT_NOBITS)
    {
      memset(shdr->sh_addr, 0, shdr->sh_size);
    }
    heap_acquire_lock();
    free(shdr);
    heap_release_lock();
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