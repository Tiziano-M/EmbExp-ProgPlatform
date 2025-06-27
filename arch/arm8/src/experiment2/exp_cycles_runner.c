#include "config.h"

// this is the abstraction module for the low level assembly code exp_cycles_run_asm.S

#ifdef RUN_CYCLES

#if !defined(__has_include)
#  error "need __has_include"
#endif

#if !__has_include("experiment/asm_setup_1.h")
#  error "need at least asm code to setup state 1"
#endif

#if __has_include("experiment/asm_setup_2.h")
#  define EXP_HAS_INPUT_2
#endif

#include "cache.h"
#include <stdint.h>

uint64_t expmem_byte_to_word(uint8_t v) {
  uint64_t w = v;
  return ((w << 56) | (w << 48) | (w << 40) | (w << 32) |
          (w << 24) | (w << 16) | (w << 8 ) | (w << 0 ));
}

// memory space allocated for experiments
extern uint64_t _experiment_memory[32 * 1024 * 8 / 8];
void _clean_experiment_memory(uint64_t default_val) {
  int length = sizeof(_experiment_memory)/sizeof(uint64_t);
  for (int i = 0; i < length; i++) {
    _experiment_memory[i] = default_val;
  }
}

void _clean_experiment_memory_run1() {
  _clean_experiment_memory(EXPMEM_1_DEFAULT_VALUE);
}

#ifdef EXP_HAS_INPUT_2
void _clean_experiment_memory_run2() {
  _clean_experiment_memory(EXPMEM_2_DEFAULT_VALUE);
}
#endif

void _scamv_run1();
void _scamv_run2();

void _cycles_run(void (*_clean_mem_run)(), void (*_scamv_run)());

extern uint64_t _scamv_cycles_sum;

uint64_t cycles_run_mult_compare(uint8_t _input_id, uint8_t n) {
  void (*_clean_mem_run)()   = 0;
  void (*_scamv_run__)()     = 0;
  uint64_t cycles = 0;

  switch (_input_id) {
    case 1:
      _clean_mem_run = _clean_experiment_memory_run1;
      _scamv_run__   = _scamv_run1;
      break;
#ifdef EXP_HAS_INPUT_2
    case 2:
      _clean_mem_run = _clean_experiment_memory_run2;
      _scamv_run__   = _scamv_run2;
      break;
#endif
    default:
      while (1);
  }

  for (uint8_t i = n; i > 0; i--) {
    _cycles_run(_clean_mem_run, _scamv_run__);
    cycles += (_scamv_cycles_sum / CYCLES_NUM_ROUNDS);
  }

  return (cycles / n);
}

#endif // RUN_CYCLES

