#include "config.h"

#ifdef RUN_CACHE

#include "lib/printf.h"
#include "mmu.h"
#include "cache.h"

#include "experiment/exp_cache_runner.h"


#define __UNUSED __attribute__((unused))
#define __ALIGN(x) __attribute__ ((aligned (x)))
#define PAGE_SIZE (4096)
/* page table memory */
uint64_t page_table_l1[L1_TABLE_ENTRIES] __ALIGN(PAGE_SIZE);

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

  // second cacheable alias for rpi3, but problem for rpi4 device memory
  //l1_set_translation(page_table_l1, 0xC0000000, 0, 1);

#if defined(__PROGPLAT_BOARD__RPI4)
  // TODO: dirty quick fix for rpi4 device memory
  l1_set_translation(page_table_l1, 0xC0000000, 0xC0000000, 0);
#elif defined(__PROGPLAT_BOARD__RPI5)
  // TODO: dirty quick fix for rpi5 device memory
  l1_set_translation(page_table_l1, 0x1c00000000UL, 0x1c00000000UL, 0);
#endif

  enable_mmu();
}

#define CACHEABLE(x) ((void *)(((uint64_t)(&x)) + 0x80000000))
#define ALIAS(x)     ((void *)(((uint64_t)(&x)) + 0x40000000))

// allocated data for cache state data structures
#ifdef RUN_2EXPS
static cache_state cache1;
static cache_state cache2;
#elif defined RUN_1EXPS
static cache_state cache;
#else
  #error "no experiment type selected"
#endif


#ifndef SINGLE_EXPERIMENTS
void run_cache_experiment() {
  uint16_t diff = 0;
  // setup and enable mmu
  basic_mmu();

  // prime TLB
  volatile uint64_t v __UNUSED = 0;
  v = *((uint64_t *)(0x80000000));

#ifdef RUN_2EXPS

#ifdef STAT_EVAL
  reset_count_valid_cache_lines();
#endif

  // run 2 cache experiments
  diff += cache_run_mult_compare(1, cache1, NUM_MUL_RUNS);
  //  print_cache_valid(cache1);
  diff += cache_run_mult_compare(2, cache2, NUM_MUL_RUNS);
  //  print_cache_valid(cache2);
  //debug_set(cache1[0], 0);
  //debug_set(cache2[0], 0);

  //print_cache_lines_occurrences();

#ifdef RUN_CACHE_MULTIW
  #define CACHE_EQ_FUN compare_cache_bounds
  #define CACHE_SET_LOWER 0
  #define CACHE_SET_UPPER (SETS)
#elif defined RUN_CACHE_MULTIW_NUMINSET
  #define CACHE_EQ_FUN compare_cache_num_bounds
  #define CACHE_SET_LOWER 0
  #define CACHE_SET_UPPER (SETS)
#elif defined RUN_CACHE_MULTIW_SUBSET
  #define CACHE_EQ_FUN compare_cache_bounds
  #define CACHE_SET_LOWER (((SETS)/2)-3)
  #define CACHE_SET_UPPER (SETS)
#elif defined RUN_CACHE_MULTIW_SUBSET_PAGE_BOUNDARY
  #define CACHE_EQ_FUN compare_cache_bounds
  #define CACHE_SET_LOWER ((SETS)/2)
  #define CACHE_SET_UPPER (SETS)
#else
  #error "no cache experiment parameters selected"
#endif
  if (diff == 0) {
    // compare and print result of comparison
    if (CACHE_EQ_FUN(cache1, cache2, CACHE_SET_LOWER, CACHE_SET_UPPER) == 0)
      printf("RESULT: EQUAL\n");
    else
      printf("RESULT: UNEQUAL\n");
  } else {
#ifdef STAT_EVAL
      switch (eval_result()) {
        case 1:
          printf("RESULT: UNEQUAL\n");
          break;
        case 0:
          printf("INCONCLUSIVE: %d\n", diff);
          break;
        case -1:
          printf("RESULT: EQUAL\n");
          break;
        default:
          while (1);
      }
#else
      printf("INCONCLUSIVE: %d\n", diff);
#endif
  }
#elif defined RUN_1EXPS
  diff += cache_run_mult_compare(1, cache, NUM_MUL_RUNS);
  print_cache_valid(cache);
  if (diff != 0)
    printf("INCONCLUSIVE: %d\n", diff);
#else
  #error "no experiment type selected"
#endif
}
#endif // !SINGLE_EXPERIMENTS

#endif // RUN_CACHE
