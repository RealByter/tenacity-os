; Defined in isr.c
[extern isr_handler]
[extern irq_handler]
[extern LAPIC_BASE_ADDRESS]
[extern current_tasks_TCB]
[extern get_core_id]
[extern fb_write_char]
[extern schedule]
[extern current_processes]
[extern vmm_switch_page_directory]
[extern tss_list]
[extern ipi_handler]
[extern ipi_buffer]

; Common ISR code
isr_common_stub:
	pushad
  cld
  push esp
	call isr_handler
  pop ebx
	popad
	add esp, 8 ; clears the interrupt number and error code
  ; set the interrupt flag
	; mov eax, dword [esp + 4] ; eflags
  ; or eax, 1 << 9
  ; mov dword [esp + 4], eax
	iret 

; Common IRQ code. Identical to ISR code except for the 'call' 
; and the 'pop ebx'
irq_common_stub:
    pushad
    push esp
    cld
    call irq_handler ; Different than the ISR code
    ; mov esp, eax
    pop ebx ; get rid of the esp value
    ; cmp eax, 0
    ; je skip
    
    mov ebx, [LAPIC_BASE_ADDRESS]
    mov [ebx+0xB0], dword 0
    popad
    add esp, 8 ; clears the interrupt number and error code
    iret 
	
; We don't get information about which interrupt was caller
; when the handler is run, so we will need to have a different handler
; for every interrupt.
; Furthermore, some interrupts push an error code onto the stack but others
; don't, so we will push a dummy error code for those which don't, so that
; we have a consistent stack for all of them.

; First make the ISRs global
global isr0
global isr1
global isr2
global isr3
global isr4
global isr5
global isr6
global isr7
global isr8
global isr9
global isr10
global isr11
global isr12
global isr13
global isr14
global isr15
global isr16
global isr17
global isr18
global isr19
global isr20
global isr21
global isr22
global isr23
global isr24
global isr25
global isr26
global isr27
global isr28
global isr29
global isr30
global isr31
; IRQs
global irq0
global irq1
global irq2
global irq3
global irq4
global irq5
global irq6
global irq7
global irq8
global irq9
global irq10
global irq11
global irq12
global irq13
global irq14
global irq15
global syscall_handler
; APIC
global ipi1
global spurious_vector

; 0: Divide By Zero Exception
isr0:
    push dword 0
    push dword 0
    jmp isr_common_stub

    

; 1: Debug Exception
isr1:
    
    push dword 0
    push dword 1
    jmp isr_common_stub

; 2: Non Maskable Interrupt Exception
isr2:
    
    push dword 0
    push dword 2
    jmp isr_common_stub

; 3: Int 3 Exception
isr3:
    
    push dword 0
    push dword 3
    jmp isr_common_stub

; 4: INTO Exception
isr4:
    
    push dword 0
    push dword 4
    jmp isr_common_stub

; 5: Out of Bounds Exception
isr5:
    
    push dword 0
    push dword 5
    jmp isr_common_stub

; 6: Invalid Opcode Exception
isr6:
    
    push dword 0
    push dword 6
    jmp isr_common_stub

; 7: Coprocessor Not Available Exception
isr7:
    
    push dword 0
    push dword 7
    jmp isr_common_stub

; 8: Double Fault Exception (With Error Code!)
isr8:
    
    push dword 8
    jmp isr_common_stub

; 9: Coprocessor Segment Overrun Exception
isr9:
    
    push dword 0
    push dword 9
    jmp isr_common_stub

; 10: Bad TSS Exception (With Error Code!)
isr10:
    
    push dword 10
    jmp isr_common_stub

; 11: Segment Not Present Exception (With Error Code!)
isr11:
    
    push dword 11
    jmp isr_common_stub

; 12: Stack Fault Exception (With Error Code!)
isr12:
    
    push dword 12
    jmp isr_common_stub

; 13: General Protection Fault Exception (With Error Code!)
isr13:
    
    push dword 13
    jmp isr_common_stub

; 14: Page Fault Exception (With Error Code!)
isr14:
    
    push dword 14
    jmp isr_common_stub

; 15: Reserved Exception
isr15:
    
    push dword 0
    push dword 15
    jmp isr_common_stub

; 16: Floating Point Exception
isr16:
    
    push dword 0
    push dword 16
    jmp isr_common_stub

; 17: Alignment Check Exception
isr17:
    
    push dword 0
    push dword 17
    jmp isr_common_stub

; 18: Machine Check Exception
isr18:
    
    push dword 0
    push dword 18
    jmp isr_common_stub

; 19: Reserved
isr19:
    
    push dword 0
    push dword 19
    jmp isr_common_stub

; 20: Reserved
isr20:
    
    push dword 0
    push dword 20
    jmp isr_common_stub

; 21: Reserved
isr21:
    
    push dword 0
    push dword 21
    jmp isr_common_stub

; 22: Reserved
isr22:
    
    push dword 0
    push dword 22
    jmp isr_common_stub

; 23: Reserved
isr23:
    
    push dword 0
    push dword 23
    jmp isr_common_stub

; 24: Reserved
isr24:
    
    push dword 0
    push dword 24
    jmp isr_common_stub

; 25: Reserved
isr25:
    
    push dword 0
    push dword 25
    jmp isr_common_stub

; 26: Reserved
isr26:
    
    push dword 0
    push dword 26
    jmp isr_common_stub

; 27: Reserved
isr27:
    
    push dword 0
    push dword 27
    jmp isr_common_stub

; 28: Reserved
isr28:
    
    push dword 0
    push dword 28
    jmp isr_common_stub

; 29: Reserved
isr29:
    
    push dword 0
    push dword 29
    jmp isr_common_stub

; 30: Reserved
isr30:
    
    push dword 0
    push dword 30
    jmp isr_common_stub

; 31: Reserved
isr31:
    
    push dword 0
    push dword 31
    jmp isr_common_stub

perform_context_switch:
    push eax
    cld
    call get_core_id
    mov ebp, eax
    pop eax

    ; save the previous task
    ; get the correct current process
    ; mov edi, eax
    ; mov eax, 4
    ; mul ebp
    ; add eax, current_processes
    ; xchg eax, edi
    mov edi, [current_processes]
    mov edi, [edi + ebp * 4]
    ; pop eax
    mov [edi], esp ; save the kernel stack

    mov esi, eax ; transfer the next process to esi
    mov edx, [current_processes]
    push eax
    mov eax, 4
    push edx
    mul ebp
    pop edx
    add edx, eax
    pop eax
    mov [edx], esi
    ; mov [edx + ebp * 4], esi ; put the next process in the current process

    mov eax, [esi + 8] ; get the page_directory
    ; switch the page directory
    jmp changing
    changing:
    push ebp
    push esi
    push eax
    cld
    call vmm_switch_page_directory
    pop eax
    pop esi
    pop ebp
    jmp afterchanging
    afterchanging:

    ; switching to the next task
    mov esp, [esi] 
    mov ecx, [esp + 40] ; getting the eip 

    ; set the esp0 in the tss to be the top of the kernel stack
    mov eax, 104 ; sizeof(tss_entry_t)
    mul ebp
    mov ebx, [tss_list]
    add ebx, eax
    mov edx, [esi + 12]
    add edx, 4096
    mov [ebx + 4], edx

    cmp ecx, 0x80000000 ; check if the next process is a kernel or user process
    jb change_to_user_segments

    ; load the kernel stack
    ; chnage the registers to the kernel's
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    jmp continue_context_switch

    change_to_user_segments:
    ; change the registers to the userspace's
    mov ax, 0x23
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    continue_context_switch:
    
    mov eax, 12
    mul ebp
    mov ebx, [ipi_buffer]
    add ebx, eax
    jmp ebxvalue
    ebxvalue:
    mov [ebx + 8], dword 0

    jmp finish_handling

finish_handling:
    ; send EOI
    mov ebx, [LAPIC_BASE_ADDRESS]
    mov [ebx + 0xB0], dword 0

    popad
    add esp, 8
    iretd

; IRQ handlers
irq0:
	; error code and vector number
    push dword 0
    push dword 32

    ; save the context
    pushad

    ; call the schedule function
    push esp
    cld
    call schedule
    pop ebx
    cmp eax, 0
    jne perform_context_switch
    jmp finish_handling

irq1:
	
	push dword 1
	push dword 33
	jmp irq_common_stub

irq2:
	
	push dword 2
	push dword 34
	jmp irq_common_stub

irq3:
	
	push dword 3
	push dword 35
	jmp irq_common_stub

irq4:
	
	push dword 4
	push dword 36
	jmp irq_common_stub

irq5:
	
	push dword 5
	push dword 37
	jmp irq_common_stub

irq6:
	
	push dword 6
	push dword 38
	jmp irq_common_stub

irq7:
	
	push dword 7
	push dword 39
	jmp irq_common_stub

irq8:
	
	push dword 8
	push dword 40
	jmp irq_common_stub

irq9:
	
	push dword 9
	push dword 41
	jmp irq_common_stub

irq10:
	
	push dword 10
	push dword 42
	jmp irq_common_stub

irq11:
	
	push dword 11
	push dword 43
	jmp irq_common_stub

irq12:
	
	push dword 12
	push dword 44
	jmp irq_common_stub

irq13:
	
	push dword 13
	push dword 45
	jmp irq_common_stub

irq14:
	
	push dword 14
	push dword 46
	jmp irq_common_stub

irq15:
	
	push dword 15
	push dword 47
	jmp irq_common_stub

syscall_handler: ; 0x80
  push dword 96
  push dword 128
  jmp irq_common_stub

ipi1:
  ; error code and vector number
  push dword 222
	push dword 254

  ; save the context
  pushad

  ; call the schedule function
  push esp
  cld
  call ipi_handler
  pop ebx
  cmp eax, 0
  jne perform_context_switch
  jmp finish_handling

spurious_vector:
	
	push dword 223
	push dword 255
	jmp irq_common_stub