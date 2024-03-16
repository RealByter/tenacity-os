#include "lapic.h"
#include "user_interface.h"
#include "serial_port.h"
#include "isr.h"
#include "scheduler.h"
#include "hhdm.h"
#include "ioapic.h"

uint32 LAPIC_BASE_ADDRESS = 0;
extern uint32 LAPIC_BASE_ADDRESS;
IPI_data *ipi_buffer = NULL;
uint32 num_of_cores = 1;
uint8 *activated_aps = NULL;

// ----------------------------------------------------------------
// Disabling PIC
#define PIC_COMMAND_MASTER 0x20
#define PIC_COMMAND_SLAVE 0xa0
#define PIC_DATA_MASTER 0x21
#define PIC_DATA_SLAVE 0xa1

#define PIC_ICW_1 0x11
#define PIC_ICW_2_M 0x20
#define PIC_ICW_2_S 0x28
#define PIC_ICW_3_M 0x2
#define PIC_ICW_3_S 0x4
#define PIC_ICW_4 0x01

void lapic_disable_pic()
{
  outb(PIC_COMMAND_MASTER, PIC_ICW_1);
  outb(PIC_COMMAND_SLAVE, PIC_ICW_1);
  outb(PIC_DATA_MASTER, PIC_ICW_2_M);
  outb(PIC_DATA_SLAVE, PIC_ICW_2_S);
  outb(PIC_DATA_MASTER, PIC_ICW_3_M);
  outb(PIC_DATA_SLAVE, PIC_ICW_3_S);
  outb(PIC_DATA_MASTER, PIC_ICW_4);
  outb(PIC_DATA_SLAVE, PIC_ICW_4);
  outb(PIC_DATA_MASTER, 0xFF);
  outb(PIC_DATA_SLAVE, 0xFF);
}
//----------------------------------------------------------------

void lapic_write_reg(uint32 offset, uint32 value)
{
  volatile uint32 *lapic_register = (volatile uint32 *)(LAPIC_BASE_ADDRESS + offset);
  *lapic_register = value;
}

uint32 lapic_read_reg(uint32 offset)
{
  volatile uint32 *lapic_register = (volatile uint32 *)(LAPIC_BASE_ADDRESS + offset);
  return *lapic_register;
}

void lapic_send_ipi(sint32 target)
{
  if (target < 0)
  {
    target *= -1;
    uint32 icr_low = 0xFE; // ipi handler being vector number 254/0xFE
    icr_low |= (1 << 14);  // assert
    icr_low |= (target & 0x03) << 18;
    lapic_write_reg(LAPIC_ICR_LOW, icr_low);
  }
  else
  {
    lapic_write_reg(LAPIC_ICR_HIGH, target << 24);
    lapic_write_reg(LAPIC_ICR_LOW, 0xFE | (1 << 14)); // ipi handler vecotr number and assert
  }

  do
  {
    asm volatile("pause" : : : "memory");
  } while (lapic_read_reg(LAPIC_ICR_LOW) & (1 << 12)); // wait for delivery
}

void lapic_get_base_address()
{
  uint32 eax, edx;
  uint32 ecx = 0x1B;
  asm volatile("rdmsr" : "=a"(eax), "=d"(edx) : "c"(ecx));
  LAPIC_BASE_ADDRESS = eax & 0xfffff000;
}

uint8 first = 1;
void activate_lapic()
{
  lapic_write_reg(LAPIC_ERROR_STATUS, 0);
  uint32 spurious_vector = lapic_read_reg(LAPIC_SPURIOUS_VECTOR);
  spurious_vector |= 0x000001FF; // set the enable lapic flag and set the vector number for the spurious vector to be 255
  lapic_write_reg(LAPIC_SPURIOUS_VECTOR, spurious_vector);
  lapic_write_reg(LAPIC_LINT0, 0x8700);
  lapic_write_reg(LAPIC_LINT1, 0x8400);
}

void lapic_activate_timer()
{
  register_interrupt_handler(IRQ0, schedule);
  // Configure timer register
  uint32 timer_register = 32; // vector number
  timer_register |= 0x20000;  // periodic timer
  lapic_write_reg(LAPIC_TIMER, timer_register);

  // Configure divisor
  uint32 divisor = lapic_read_reg(LAPIC_TIMER_DIVISOR);
  divisor = (divisor & 0xFFFFFFF0) | 0x00000008;
  lapic_write_reg(LAPIC_TIMER_DIVISOR, divisor);

  // Set the initial count
  lapic_write_reg(LAPIC_TIMER_INITIAL_COUNT, 32768);

  asm volatile("sti");
}

void disable_timer()
{
  lapic_write_reg(LAPIC_TIMER_INITIAL_COUNT, 0);
}

void lapic_initialize_cores(uint32 amount_of_cores)
{
  num_of_cores = amount_of_cores;
  heap_acquire_lock();
  activated_aps = malloc(sizeof(uint8) * num_of_cores);
  heap_release_lock();
  activated_aps[get_core_id()] = 1;

  for (uint32 i = 0; i < num_of_cores; i++)
  {
    if (i == get_core_id())
    {
      continue;
    }

    lapic_write_reg(LAPIC_ERROR_STATUS, 0);
    lapic_write_reg(LAPIC_ICR_HIGH, i << 24);
    lapic_write_reg(LAPIC_ICR_LOW, 0x500); // INIT
    do
    {
      asm volatile("pause" : : : "memory");
    } while (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) & (1 << 12)); // wait for delivery
    wait_ticks(10);
    // send STARTUP IPI (twice)
    for (uint32 j = 0; j < 2; j++)
    {
      lapic_write_reg(LAPIC_ERROR_STATUS, 0);
      lapic_write_reg(LAPIC_ICR_HIGH, i << 24);
      lapic_write_reg(LAPIC_ICR_LOW, 0x608); // SIPI
      do
      {
        asm volatile("pause" : : : "memory");
      } while (*((volatile uint32 *)(LAPIC_BASE_ADDRESS + 0x300)) & (1 << 12)); // wait for delivery
      wait_ticks(2);                                                            // wait 200 usec
    }

    while (!activated_aps[i])
      ;
  }
}

uint32 ipi_handler(registers_t *context)
{
  // printf("handling at:%d\n", current_processes[get_core_id()]->id);
  uint32 return_value = 0;
  if (ipi_buffer[get_core_id()].type == IPI_MAP_PAGE)
  {
    IPI_map_page *package = (IPI_map_page *)ipi_buffer[get_core_id()].data;
    uint32 *addr = package->addr;
    uint32 entry = package->entry;
    virtual_addr virt = package->virt;

    *addr = entry;
    if (virt)
    {
      vmm_flush_tlb_entry(virt);
    }

    heap_acquire_lock();
    free(package);
    heap_release_lock();
  }
  else if(ipi_buffer[get_core_id()].type == IPI_SWITCH_PROCESS)
  {
    return_value = ipi_buffer[get_core_id()].data;
  }

  // ipi_buffer[get_core_id()].pending = 0;
  return return_value;
}

void lapic_map_to_virtual(page_directory_t *directory)
{
  uint32 general_flags = PTE_PRESENT | PTE_WRITABLE | PTE_DONT_UNMAP;
  // vmm_map_page_with_flags(LAPIC_BASE_ADDRESS, LAPIC_BASE_ADDRESS, general_flags, general_flags);
  hhdm_map_page_with_flags(LAPIC_BASE_ADDRESS, LAPIC_BASE_ADDRESS, general_flags, general_flags);
}

void lapic_setup_ipi(uint32 amount_of_cores)
{
  heap_acquire_lock();
  ipi_buffer = malloc(sizeof(IPI_data) * amount_of_cores);
  heap_release_lock();
  for(uint32 i = 0; i < amount_of_cores; i++)
  {
    printf("%d;%x\n", i, &(ipi_buffer[i].pending));
  }
  heap_release_lock();
  asm volatile("jmp printed");
  asm volatile("printed:");
}

uint32 lapic_get_cores_num()
{
  return num_of_cores;
}

void lapic_set_ap_as_awaken()
{
  if (activated_aps != NULL)
  {
    activated_aps[get_core_id()] = 1;
  }
}

uint8 lapic_get_ap_state(uint32 id)
{
  return activated_aps[id];
}