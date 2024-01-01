ENTRY(loader)               

SECTIONS {
  . = 0x001000000;         

  .text ALIGN (0x4000) : 
  {
      *(.text)           
  }

  .rodata ALIGN (0x4000) : 
  {
      *(.rodata*)         
  }

  trampoline ALIGN (0x4000) : 
  {
_TRAMPOLINE_CODE_START_ = .;
      trampoline_code.o
_TRAMPOLINE_CODE_END_ = .;
  }

  .data ALIGN (0x4000) :  
  {
      *(.data)             
  }

  .bss ALIGN (0x4000) :   
  {
      *(COMMON)            
      *(.bss)             
  }
_KERNEL_END_ = .;
}