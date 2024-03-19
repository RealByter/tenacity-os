#pragma once
#include "types.h"

typedef uint16 Elf32_Half;  // Unsigned half int
typedef uint32 Elf32_Off;   // Unsigned offset
typedef uint32 Elf32_Addr;  // Unsigned address
typedef uint32 Elf32_Word;  // Unsigned int
typedef sint32 Elf32_Sword; // Signed int

#define ELF_NIDENT 16

typedef struct
{
  uint8 e_ident[ELF_NIDENT];
  Elf32_Half e_type;
  Elf32_Half e_machine;
  Elf32_Word e_version;
  Elf32_Addr e_entry;
  Elf32_Off e_phoff;
  Elf32_Off e_shoff;
  Elf32_Word e_flags;
  Elf32_Half e_ehsize;
  Elf32_Half e_phentsize;
  Elf32_Half e_phnum;
  Elf32_Half e_shentsize;
  Elf32_Half e_shnum;
  Elf32_Half e_shstrndx;
} Elf32_Ehdr;

enum Elf_Ident
{
  EI_MAG0 = 0,       // 0x7F
  EI_MAG1 = 1,       // 'E'
  EI_MAG2 = 2,       // 'L'
  EI_MAG3 = 3,       // 'F'
  EI_CLASS = 4,      // Architecture (32/64)
  EI_DATA = 5,       // Byte Order
  EI_VERSION = 6,    // ELF Version
  EI_OSABI = 7,      // OS Specific
  EI_ABIVERSION = 8, // OS Specific
  EI_PAD = 9         // Padding
};

#define ELFMAG0 0x7F // e_ident[EI_MAG0]
#define ELFMAG1 'E'  // e_ident[EI_MAG1]
#define ELFMAG2 'L'  // e_ident[EI_MAG2]
#define ELFMAG3 'F'  // e_ident[EI_MAG3]

#define ELFDATA2LSB (1) // Little Endian
#define ELFCLASS32 (1)  // 32-bit Architecture

enum Elf_Type
{
  ET_NONE, // Unkown Type
  ET_REL,  // Relocatable File
  ET_EXEC, // Executable File
  // ET_DYN,
  // ET_CORE,
  // ET_LOPROC = 0xff00,
  // ET_HIPROC = 0xffff
};

#define EM_386 (3)     // x86 Machine Type
#define EV_CURRENT (1) // ELF Current Version

typedef struct
{
  Elf32_Word sh_name;
  Elf32_Word sh_type;
  Elf32_Word sh_flags;
  Elf32_Addr sh_addr;
  Elf32_Off sh_offset;
  Elf32_Word sh_size;
  Elf32_Word sh_link;
  Elf32_Word sh_info;
  Elf32_Word sh_addralign;
  Elf32_Word sh_entsize;
} Elf32_Shdr;

#define SHN_UNDEF (0x00) // Undefined/Not present

enum ShT_Types
{
  SHT_NULL = 0,     // Null section
  SHT_PROGBITS = 1, // Program information
  SHT_SYMTAB = 2,   // Symbol table
  SHT_STRTAB = 3,   // String table
  SHT_RELA = 4,     // Relocation (w/ addend)
  SHT_NOBITS = 8,   // Not present in file
  SHT_REL = 9,      // Relocation (no addend)
};

enum ShT_Attributes
{
  SHF_WRITE = 0x01, // Writable section
  SHF_ALLOC,  // Exists in memory
  SHF_EXECINSTR
};

typedef struct
{
  Elf32_Word st_name;
  Elf32_Addr st_value;
  Elf32_Word st_size;
  uint8 st_info;
  uint8 st_other;
  Elf32_Half st_shndx;
} Elf32_Sym;

#define ELF32_ST_BIND(INFO) ((INFO) >> 4)
#define ELF32_ST_TYPE(INFO) ((INFO) & 0x0F)

enum StT_Bindings
{
  STB_LOCAL = 0,  // Local scope
  STB_GLOBAL = 1, // Global scope
  STB_WEAK = 2    // Weak, (ie. __attribute__((weak)))
};

enum StT_Types
{
  STT_NOTYPE = 0, // No type
  STT_OBJECT = 1, // Variables, arrays, etc.
  STT_FUNC = 2    // Methods or functions
};

typedef struct
{
  Elf32_Word p_type;
  Elf32_Off p_offset;
  Elf32_Addr p_vaddr;
  Elf32_Addr p_paddr;
  Elf32_Word p_filesz;
  Elf32_Word p_memsz;
  Elf32_Word p_flags;
  Elf32_Word p_align;
} Elf32_Phdr;

uint8 elf_check_file(Elf32_Ehdr *hdr);
uint8 elf_check_supported(Elf32_Ehdr *hdr);
void *elf_load_exec(Elf32_Ehdr *hdr, sint32 fd);
void *elf_load_rel(Elf32_Ehdr *hdr);
Elf32_Shdr *elf_sheader(Elf32_Ehdr *hdr);
Elf32_Shdr *elf_section(Elf32_Ehdr *hdr, sint32 i);
char *elf_str_table(Elf32_Ehdr *hdr);
char *elf_lookup_string(Elf32_Ehdr *hdr, int offset);
sint32 elf_get_symval(Elf32_Ehdr *hdr, int table, uint32 i);