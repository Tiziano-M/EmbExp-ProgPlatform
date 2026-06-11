#include "mmu.h"

#if L1_TABLE_ENTRIES == 128
  #define TCR_T0SZ  27
#elif L1_TABLE_ENTRIES == 4
  #define TCR_T0SZ  32
#else
  #error "Unsupported L1_TABLE_ENTRIES value"
#endif

// PS field: physical address size
#if defined(__PROGPLAT_BOARD__RPI5)
  #define TCR_PS (2 << 16)
#else
  #define TCR_PS (0 << 16)
#endif

#define TCR_TG0   (0b00 << 14)  // 4KB granule
#define TCR_SH0   (0b11 << 12)  // inner shareable
#define TCR_ORGN0 (0b01 << 10)  // outer WB+WA
#define TCR_IRGN0 (0b10 <<  8)  // inner WB+WA

#define TCR_VAL (TCR_PS | TCR_TG0 | TCR_SH0 | TCR_ORGN0 | TCR_IRGN0 | TCR_T0SZ)

void init_mmu() {
  // Initialize translation table control registers
  unsigned int val = TCR_VAL;
  asm (
       "MSR TCR_EL3, %x[input_i]"
       :
       : [input_i] "r" (val)
       );
  // 4GB space 4KB granularity for L2
  // Inner-shareable.
  // Normal Inner and Outer Cacheable.

  val = 0xFF440400;
  asm (
       "MSR MAIR_EL3, %x[input_i]"
       :
       : [input_i] "r" (val)
       );
  // ATTR0 Device-nGnRnE ATTR1 Device.
  // ATTR2 Normal Non-Cacheable. 
  // ATTR3 Normal Cacheable.
}

uint64_t set_l1(void * l1) {
  uint64_t l1_pt_add = (uint64_t)l1;
  // l1_lage_table must be a 4KB-aligned address.
  asm (
       "MSR TTBR0_EL3, %x[input_i]"
       :
       : [input_i] "r" (l1_pt_add)
       );
  return 0;
}


void l1_set_translation(uint64_t * l1, uint64_t va, uint64_t pa, uint64_t cacheable) {
  uint64_t idx = (va / L1_PAGE_SIZE);
  // the physical address to map to is the base entry value (aligning it to the l1 page size)
  uint64_t entry = (pa / L1_PAGE_SIZE) * L1_PAGE_SIZE;
  if (cacheable == 0)
    entry |= 0x00000741;
  else
    entry |= 0x0000074D;
  l1[idx] = entry;
}

void enable_smp(void) {
  // on A53 and A72, have to enable the flag SMP/SMPEN (hardware management of coherency) before enabling caches (even if there is only one core in the system),MMU, TLB maintenance operations - see A53 TRM page 182, see A72 TRM page 208
  // the flag is in the register S3_1_C15_C2_1, which is called CPUECTLR_EL1 on A53 and A72 - holds an implementation defined configuration

  // Option: Conditionally set SMP bit only if implemented
  // Check via ID registers (optional defensive code)
  //uint64_t midr;
  //asm volatile ("MRS %0, MIDR_EL1" : "=r"(midr));
  //if ((midr & 0xFFF0) == 0xD030 || (midr & 0xFFF0) == 0xD070) {

#if defined(CORTEX_A53) || defined(CORTEX_A72)
  uint64_t smp;
  asm (
       "MRS %x[result], S3_1_C15_C2_1"
       : [result] "=r" (smp)
       : 
       );
  smp |= (0x1 << 6); // The SMP bit.
  asm (
       "MSR S3_1_C15_C2_1, %x[input_i]"
       :
       : [input_i] "r" (smp)
       );
#endif
}

void enable_mmu(void) {
  enable_smp();
  
  // Enable caches and the MMU.
  uint64_t sctl;
  asm (
       "MRS %x[result], SCTLR_EL3"
       : [result] "=r" (sctl)
       : 
       );
  sctl |= 0x1 << 0;  // The M bit (MMU).
  sctl |= 0x1 << 1;  // The A bit (alignment check for memory accesses).
  sctl |= 0x1 << 2;  // The C bit (data cache).
  sctl |= 0x1 << 12; // The I bit (instruction cache).
  asm (
       "MSR SCTLR_EL3, %x[input_i]"
       :
       : [input_i] "r" (sctl)
       );
  asm (
       "DSB SY"
       :
       :
       );
  asm (
       "ISB"
       :
       :
       );
}

void disable_mmu(void) {
  enable_smp();

  // disable caches and the MMU.
  uint64_t sctl;
  asm (
       "MRS %x[result], SCTLR_EL3"
       : [result] "=r" (sctl)
       : 
       );
  sctl &= ~(0x1 << 0);  // The M bit (MMU).
  sctl |=   0x1 << 1;   // The A bit (alignment check for memory accesses).
  sctl &= ~(0x1 << 2);  // The C bit (data cache).
  sctl &= ~(0x1 << 12); // The I bit (instruction cache).
  asm (
       "MSR SCTLR_EL3, %x[input_i]"
       :
       : [input_i] "r" (sctl)
       );
  asm (
       "DSB SY"
       :
       :
       );
  asm (
       "ISB"
       :
       :
       );
}
