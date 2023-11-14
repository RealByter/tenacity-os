; ; isr handler is implemented in isr.c
extern handle_interrupt

%macro interrupt_handler 1

align 16
global vector_%1_handler
vector_%1_handler:
  push dword 0
  push dword %1
  jmp common_interrupt_handler

%endmacro

%macro interrupt_handler_with_error 1

align 16
global vector_%1_handler:
vector_%1_handler:
  push dword %1
  jmp common_interrupt_handler

%endmacro

interrupt_handler 0
interrupt_handler 1
interrupt_handler 2
interrupt_handler 3
interrupt_handler 4
interrupt_handler 5
interrupt_handler 6
interrupt_handler 7
interrupt_handler_with_error 8
interrupt_handler 9
interrupt_handler_with_error 10
interrupt_handler_with_error 11
interrupt_handler_with_error 12
interrupt_handler_with_error 13
interrupt_handler_with_error 14
interrupt_handler 15
interrupt_handler 16
interrupt_handler 17
interrupt_handler 18
interrupt_handler 19
interrupt_handler 20
interrupt_handler 21
interrupt_handler 22
interrupt_handler 23
interrupt_handler 24
interrupt_handler 25
interrupt_handler 26
interrupt_handler 27
interrupt_handler 28
interrupt_handler 29
interrupt_handler 30
interrupt_handler 31
interrupt_handler 32

; Common ISR stub. It saves the processor state, sets
; up for kernel mode segments, calls the C-level fault handler,
; and finally restores the stack frame.
common_interrupt_handler:                 ; the common parts of the generic
                                          ; interrupt handler
    ; save the registers
    pusha                                 ; Pushes eax, ebx, ecx, edx, edi, esi,
                                          ; ebp, esp,

    mov     ax, ds                        ; Lower 16-bits of eax = ds.
    push    eax                           ; save the data segment descriptor

    mov     ax, 0x10                      ; load the kernel data segment
    mov     ds, ax                        ; descriptor, this is because ISR is
    mov     es, ax                        ; defined in Kernel's data segment.
    mov     fs, ax
    mov     gs, ax

    push esp
    ; call the C function
    call    handle_interrupt
    ; pop esp
    ; restore the registers
    pop esp
    pop     ebx                           ; reload the original data segment
    mov     ds, bx                        ; descriptor
    mov     es, bx
    mov     fs, bx
    mov     gs, bx

    popa                                  ; Pops edi,esi,ebp...

    ; restore the esp
    add     esp, 8                        ; Cleans up the pushed error code and
                                          ; pushed ISR number

    sti                                   ; set interrupts

    ; return to the code that got interrupted
    ; When an interrupt fires, the processor automatically pushes information
    ; about the processor state onto the stack. The code segment, instruction
    ; pointer, flags register, stack segment and stack pointer are pushed. The
    ; IRET instruction is specifically designed to return from an interrupt. It
    ; pops these values off the stack and returns the processor to the state it
    ; was in originally.
    iret
