#include "config.h"

#ifdef RUN_CYCLES

#include "lib/printf.h"
#include "mmu.h"

#include "experiment2/exp_cycles_runner.h"


#define __UNUSED __attribute__((unused))
#define __ALIGN(x) __attribute__ ((aligned (x)))
#define PAGE_SIZE (4096)
/* page table memory */
uint64_t page_table_l1[4] __ALIGN(PAGE_SIZE);

void reset_cache_experiment() {
  disable_mmu();
}

static void basic_mmu() {
  init_mmu();
  set_l1(page_table_l1);
  // Set up translation table entries in memory with looped store
  // instructions.
  // Set the level 1 translation table.
  l1_set_translation(page_table_l1, 0, 0, 0);
  l1_set_translation(page_table_l1, 0x40000000, 0, 0);
  // Executable Inner and Outer Shareable.
  // R/W at all ELs secure memory
  // AttrIdx=000 Device-nGnRnE.
  // The third entry is 1GB block from 0x80000000 to 0xBFFFFFFF.
  l1_set_translation(page_table_l1, 0x80000000, 0, 1);
  //l1_set_translation(page_table_l1, 0xC0000000, 0, 1);

  // TODO: dirty quick fix for rpi4, overwrites the last mapping, second cacheable alias
  l1_set_translation(page_table_l1, 0xC0000000, 0xC0000000, 0);

  enable_mmu();
}

#define CACHEABLE(x) ((void *)(((uint64_t)(&x)) + 0x80000000))
#define ALIAS(x)     ((void *)(((uint64_t)(&x)) + 0x40000000))

#define CYCLE_TOLERANCE 5

#ifndef SINGLE_EXPERIMENTS
void run_cycles_experiment() {
  // setup and enable mmu
  basic_mmu();

  // prime TLB
  volatile uint64_t v __UNUSED = 0;
  v = *((uint64_t *)(0x80000000));

#ifdef RUN_2EXPS
  uint64_t cycles1 = cycles_run_mult_compare(1, NUM_MUL_RUNS);
  //printf("CYCLES: %d\n", cycles1);
  uint64_t cycles2 = cycles_run_mult_compare(2, NUM_MUL_RUNS);
  //printf("CYCLES: %d\n", cycles2);

  uint64_t diff = (cycles1 > cycles2) ? (cycles1 - cycles2) : (cycles2 - cycles1);

  if (diff <= CYCLE_TOLERANCE) {
    printf("RESULT: EQUAL\n");
  } else {
    printf("RESULT: UNEQUAL\n");
  }
#elif defined RUN_1EXPS
  uint64_t cycles = cycles_run_mult_compare(1, NUM_MUL_RUNS);
  printf("CYCLES: %d\n", cycles);
#else
  #error "no experiment type selected"
#endif
}
#endif // !SINGLE_EXPERIMENTS

#endif // RUN_CYCLES
