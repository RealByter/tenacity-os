ENTRY(loader)               

SECTIONS {
  . = 0x80000000;         
  _KERNEL_START_ = .;
  .text ALIGN (0x4000) : 
  {
      *(.text)           
  }

  .rodata ALIGN (0x4000) : 
  {
      *(.rodata*)         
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