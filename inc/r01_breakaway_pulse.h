#ifndef R01_BREAKAWAY_PULSE_H
#define R01_BREAKAWAY_PULSE_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Limit energy delivered before a small movement is visible in the ADC.
 * Begin with one 4 ms breakaway pulse, coast for 4 ms, then use bounded
 * 4 ms/4 ms approach pulses until feedback movement is confirmed. Once the
 * observer confirms movement, leave the pulsing mode so the normal early
 * prebrake vote can terminate the approach.
 */
static inline uint16_t R01BreakawayPulse_GetDuty(uint32_t elapsed_ms,
                                                 bool motion_seen,
                                                 uint32_t motion_elapsed_ms)
{
  if (elapsed_ms < 4U)
  {
    return 330U;
  }
  if (elapsed_ms < 8U)
  {
    return 0U;
  }
  if (motion_seen)
  {
    /* ADC confirmation lags the mechanical breakaway. Stop adding energy
     * briefly, then resume with bounded pulses instead of continuous PWM. */
    if (motion_elapsed_ms < 4U || ((motion_elapsed_ms - 4U) % 8U) >= 4U)
    {
      return 0U;
    }
    return 220U;
  }
  if (((elapsed_ms - 8U) % 8U) >= 4U)
  {
    return 0U;
  }
  /* B14's third +3 us move crossed the 8-count raw guard. Keep the adaptive
   * increase modest while retaining the bounded pulse envelope. */
  return (elapsed_ms >= 24U) ? 240U : 220U;
}

static inline bool R01BreakawayPulse_IsCounterDriveOn(uint32_t brake_elapsed_ms,
                                                       uint16_t direction_pause_ms,
                                                       uint16_t pulse_width_ms)
{
  return brake_elapsed_ms < ((uint32_t)direction_pause_ms + pulse_width_ms);
}

static inline bool R01BreakawayPulse_ShouldAbortWithoutMotion(bool expired,
                                                              bool motion_seen)
{
  return expired && !motion_seen;
}

static inline bool R01BreakawayPulse_ShouldCoastOnRawGuard(uint8_t guard_reason,
                                                           bool motion_seen)
{
  return (guard_reason == 2U) && !motion_seen;
}

#endif
