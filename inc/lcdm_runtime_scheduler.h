#ifndef LCDM_RUNTIME_SCHEDULER_H
#define LCDM_RUNTIME_SCHEDULER_H

#include <stdint.h>

/* Consume one real HAL tick observation; do not replay stale 1 ms slots. */
static inline uint32_t LcdmRuntimeScheduler_ConsumeElapsed(uint32_t *last_tick_ms,
                                                           uint32_t now_ms)
{
  uint32_t elapsed_ms = now_ms - *last_tick_ms;
  if (elapsed_ms != 0U)
  {
    *last_tick_ms = now_ms;
  }
  return elapsed_ms;
}

#endif
