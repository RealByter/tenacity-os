; Defined in isr.c
[extern isr_handler]
[extern irq_handler]
[extern LAPIC_BASE_ADDRESS]
[extern current_tasks_TCB]
[extern get_core_id]
[extern fb_write_char]
[extern schedule]
[extern current_process]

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
    jmp skip

    ; Switch task
    
    push eax ; save eax since the return value is put in it
    cld
    call get_core_id
    mov ebx, eax
    pop eax
    jmp save_previous_task
save_previous_task:
    ; Save previous task's state
    mov edi, [current_tasks_TCB + ebx * 4]
    ; mov edi, [edi] ; 0 is the offset of kernel_top_stack 
    mov [edi], esp

change_to_next_text:
    ; Load next task's state
    mov esi, eax
    mov [current_tasks_TCB + ebx * 4], esi
    mov esp, [esi]
    
    ; Load the page directory of the next task
    ; mov eax, [esi + current_tasks_TCB + ebx * 4]  ; eax = address of the page directory for the next task
    ; ; Use the two-step process to load CR3
    ; mov ebx, eax
    ; mov eax, ebx
    ; mov cr3, eax  ; Load the new page table into CR3
skip:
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
    mov ebp, esp
    ; error code and vector number
    push byte 0
    push byte 0

    ; save the context
    pushad
    push esp

    ; call the schedule function
    cld
    call schedule
    pop ebx

    ; later here is where you get the core id

    ; save the previous task
    ; get the correct current process
    mov ebx, [current_process]

    ; get the type of process (kernel/user)
    mov ecx, [ebx + 20]
    cmp ecx, 0 ; meaning it's a kernel process
    je skip_user_stack_save


    skip_user_stack_save:




    

; 1: Debug Exception
isr1:
    
    push byte 0
    push byte 1
    jmp isr_common_stub

; 2: Non Maskable Interrupt Exception
isr2:
    
    push byte 0
    push byte 2
    jmp isr_common_stub

; 3: Int 3 Exception
isr3:
    
    push byte 0
    push byte 3
    jmp isr_common_stub

; 4: INTO Exception
isr4:
    
    push byte 0
    push byte 4
    jmp isr_common_stub

; 5: Out of Bounds Exception
isr5:
    
    push byte 0
    push byte 5
    jmp isr_common_stub

; 6: Invalid Opcode Exception
isr6:
    
    push byte 0
    push byte 6
    jmp isr_common_stub

; 7: Coprocessor Not Available Exception
isr7:
    
    push byte 0
    push byte 7
    jmp isr_common_stub

; 8: Double Fault Exception (With Error Code!)
isr8:
    
    push byte 8
    jmp isr_common_stub

; 9: Coprocessor Segment Overrun Exception
isr9:
    
    push byte 0
    push byte 9
    jmp isr_common_stub

; 10: Bad TSS Exception (With Error Code!)
isr10:
    
    push byte 10
    jmp isr_common_stub

; 11: Segment Not Present Exception (With Error Code!)
isr11:
    
    push byte 11
    jmp isr_common_stub

; 12: Stack Fault Exception (With Error Code!)
isr12:
    
    push byte 12
    jmp isr_common_stub

; 13: General Protection Fault Exception (With Error Code!)
isr13:
    
    push byte 13
    jmp isr_common_stub

; 14: Page Fault Exception (With Error Code!)
isr14:
    
    push byte 14
    jmp isr_common_stub

; 15: Reserved Exception
isr15:
    
    push byte 0
    push byte 15
    jmp isr_common_stub

; 16: Floating Point Exception
isr16:
    
    push byte 0
    push byte 16
    jmp isr_common_stub

; 17: Alignment Check Exception
isr17:
    
    push byte 0
    push byte 17
    jmp isr_common_stub

; 18: Machine Check Exception
isr18:
    
    push byte 0
    push byte 18
    jmp isr_common_stub

; 19: Reserved
isr19:
    
    push byte 0
    push byte 19
    jmp isr_common_stub

; 20: Reserved
isr20:
    
    push byte 0
    push byte 20
    jmp isr_common_stub

; 21: Reserved
isr21:
    
    push byte 0
    push byte 21
    jmp isr_common_stub

; 22: Reserved
isr22:
    
    push byte 0
    push byte 22
    jmp isr_common_stub

; 23: Reserved
isr23:
    
    push byte 0
    push byte 23
    jmp isr_common_stub

; 24: Reserved
isr24:
    
    push byte 0
    push byte 24
    jmp isr_common_stub

; 25: Reserved
isr25:
    
    push byte 0
    push byte 25
    jmp isr_common_stub

; 26: Reserved
isr26:
    
    push byte 0
    push byte 26
    jmp isr_common_stub

; 27: Reserved
isr27:
    
    push byte 0
    push byte 27
    jmp isr_common_stub

; 28: Reserved
isr28:
    
    push byte 0
    push byte 28
    jmp isr_common_stub

; 29: Reserved
isr29:
    
    push byte 0
    push byte 29
    jmp isr_common_stub

; 30: Reserved
isr30:
    
    push byte 0
    push byte 30
    jmp isr_common_stub

; 31: Reserved
isr31:
    
    push byte 0
    push byte 31
    jmp isr_common_stub

; IRQ handlers
irq0:
	
	push byte 0
	push byte 32
	jmp irq_common_stub

irq1:
	
	push byte 1
	push byte 33
	jmp irq_common_stub

irq2:
	
	push byte 2
	push byte 34
	jmp irq_common_stub

irq3:
	
	push byte 3
	push byte 35
	jmp irq_common_stub

irq4:
	
	push byte 4
	push byte 36
	jmp irq_common_stub

irq5:
	
	push byte 5
	push byte 37
	jmp irq_common_stub

irq6:
	
	push byte 6
	push byte 38
	jmp irq_common_stub

irq7:
	
	push byte 7
	push byte 39
	jmp irq_common_stub

irq8:
	
	push byte 8
	push byte 40
	jmp irq_common_stub

irq9:
	
	push byte 9
	push byte 41
	jmp irq_common_stub

irq10:
	
	push byte 10
	push byte 42
	jmp irq_common_stub

irq11:
	
	push byte 11
	push byte 43
	jmp irq_common_stub

irq12:
	
	push byte 12
	push byte 44
	jmp irq_common_stub

irq13:
	
	push byte 13
	push byte 45
	jmp irq_common_stub

irq14:
	
	push byte 14
	push byte 46
	jmp irq_common_stub

irq15:
	
	push byte 15
	push byte 47
	jmp irq_common_stub

syscall_handler: ; 0x80
  push byte 96
  push dword 128
  jmp irq_common_stub

ipi1:

	push dword 222
	push dword 254
	jmp irq_common_stub

spurious_vector:
	
	push dword 223
	push dword 255
	jmp irq_common_stub