// /* The processor will sometimes need to signal your kernel. Something major may
//  * have happened, such as a divide-by-zero, or a page fault. To do this, it uses
//  * the first 32 interrupts. It is therefore doubly important that all of these
//  * are mapped and non-NULL - else the CPU will triple-fault and reset.
//  *
//  *
//  * The special, CPU-dedicated interrupts are shown below.
//  *
//  *     0 - Division by zero exception
//  *     1 - Debug exception
//  *     2 - Non maskable interrupt
//  *     3 - Breakpoint exception
//  *     4 - 'Into detected overflow'
//  *     5 - Out of bounds exception
//  *     6 - Invalid opcode exception
//  *     7 - No coprocessor exception
//  *     8 - Double fault (pushes an error code)
//  *     9 - Coprocessor segment overrun
//  *     10 - Bad TSS (pushes an error code)
//  *     11 - Segment not present (pushes an error code)
//  *     12 - Stack fault (pushes an error code)
//  *     13 - General protection fault (pushes an error code)
//  *     14 - Page fault (pushes an error code)
//  *     15 - Unknown interrupt exception
//  *     16 - Coprocessor fault
//  *     17 - Alignment check exception
//  *     18 - Machine check exception
//  *     19-31 - Reserved
//  */

/* Common Definitions for PIC */
#define PIC1 0x20 /* IO base address for master PIC */
#define PIC2 0xA0 /* IO base address for slave PIC */
#define PIC1_COMMAND PIC1
#define PIC1_DATA (PIC1 + 1)
#define PIC2_COMMAND PIC2
#define PIC2_DATA (PIC2 + 1)

/* reinitialize the PIC controllers, giving them specified vector offsets
 * rather than 8h and 70h, as configured by default
 */
#define INITIALISE_COMMAND 0x11
#define PIC1_VECTOR_OFFSET 0x20 /* re-map to ISR 32 */
#define PIC2_VECTOR_OFFSET 0x28 /* re-map to ISR 40 */
#define PIC2_PORT_IN_PIC1 0x04  /* PIC1's port address for PIC2 - 00000100b */
#define PIC2_CASCADED_IDEN 0x02 /* PIC2's identity is 2 for Master (PIC1)*/
#define ICW4_8086 0x01          /* 8086/88 (MCS-80/85) mode */

/* To start using hardware interrupts Programmable Interrupt Controller (PIC)
 * needs to be configured. The PIC makes it possible to map signals from the
 * hardware to interrupts. The reasons for configuring the PIC are: Remap the
 * interrupts. The PIC uses interrupts 0 - 15 for hardware interrupts by
 * default, which conflicts with the CPU interrupts. Therefore the PIC
 * interrupts must be remapped to another interval. Select which interrupts to
 * receive. Set up the correct mode for the PIC.
 *
 * The hardware interrupts are shown in the table below:
 *
 * PIC1:
 *      0 - Timer
 *      1 - Keyboard
 *      2 - PIC 2
 *      3 - COM 2
 *      4 - COM 1
 *      5 - LPT 2
 *      6 - Floppy disk
 *      7 - LPT 1
 *
 * PIC2:
 *      8 - Real Time Clock
 *      9 - General I/O
 *     10 - General I/O
 *     11 - General I/O
 *     12 - General I/O
 *     13 - Coprocessor
 *     14 - IDE Bus
 *     15 - IDE Bus
 */

#include "types.h"

#define NUM_OF_INTERRUPTS 32 // Must be updated each time we add a new interrupt

extern char vector_0_handler[];

struct interrupt_descriptor_t {
  uint16 address_low;
  uint16 selector;
  uint8 ist;
  uint8 flags;
  uint16 address_high;
} __attribute__((packed));

struct idtr_t {
  uint16 limit;
  uint32 base;
} __attribute__((packed));

void init_idt();