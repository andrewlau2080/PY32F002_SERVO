#ifndef BOARD_TIME_H
#define BOARD_TIME_H

#include <stdint.h>

/* Convert a coherent SysTick snapshot to microseconds. If the counter has
 * reloaded before HAL_IncTick() ran, account for that pending millisecond. */
static inline uint32_t Board_MicrosFromSysTick(uint32_t hal_tick_ms,
                                               uint32_t systick_val,
                                               uint32_t reload,
                                               uint32_t ticks_per_us,
                                               uint8_t pending_or_wrapped)
{
  uint32_t phase_ticks;
  uint32_t phase_us;

  if ((reload == 0U) || (ticks_per_us == 0U))
  {
    return (hal_tick_ms + ((pending_or_wrapped != 0U) ? 1U : 0U)) * 1000U;
  }

  phase_ticks = (reload - 1U) - systick_val;
  phase_us = phase_ticks / ticks_per_us;
  return ((hal_tick_ms + ((pending_or_wrapped != 0U) ? 1U : 0U)) * 1000U) + phase_us;
}

static inline uint32_t Board_MicrosQ4FromSysTick(uint32_t hal_tick_ms,
                                                 uint32_t systick_val,
                                                 uint32_t reload,
                                                 uint32_t ticks_per_us,
                                                 uint8_t pending_or_wrapped)
{
  uint32_t phase_ticks;

  if ((reload == 0U) || (ticks_per_us == 0U))
  {
    return (hal_tick_ms + ((pending_or_wrapped != 0U) ? 1U : 0U)) * 16000U;
  }

  phase_ticks = (reload - 1U) - systick_val;
  return ((hal_tick_ms + ((pending_or_wrapped != 0U) ? 1U : 0U)) * 16000U) +
         (((phase_ticks * 16U) + (ticks_per_us / 2U)) / ticks_per_us);
}

#endif
