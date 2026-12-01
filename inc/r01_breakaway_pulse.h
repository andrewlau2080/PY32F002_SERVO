#ifndef R01_BREAKAWAY_PULSE_H
#define R01_BREAKAWAY_PULSE_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Limit energy delivered before a small movement is visible in the ADC.
 * Begin with one 5 ms breakaway pulse and coast for 4 ms. If no motion is
 * confirmed, add one 1 ms kick, coast, then use bounded 4 ms/4 ms pulses.
 * Once the observer confirms movement, use the separate bounded pulse path
 * so the normal early prebrake vote can terminate the approach.
 */
static inline uint16_t R01BreakawayPulse_GetDuty(uint32_t elapsed_ms,
                                                 bool motion_seen,
                                                 uint32_t motion_elapsed_ms)
{
  if (elapsed_ms < 5U)
  {
    return 330U;
  }
  if (elapsed_ms < 9U)
  {
    return 0U;
  }
  if (!motion_seen && (elapsed_ms == 9U))
  {
    return 330U;
  }
  if (elapsed_ms < 13U)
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
    return 260U;
  }
  if (((elapsed_ms - 13U) % 8U) >= 4U)
  {
    return 0U;
  }
  /* B21 showed that the reverse direction could receive the full bounded
   * pulse sequence without filtered motion. Raise only the late approach
   * pulses modestly; keep the initial kick and position guard unchanged. */
  return (elapsed_ms >= 29U) ? 260U : 220U;
}

static inline bool R01BreakawayPulse_IsCounterDriveOn(uint32_t brake_elapsed_ms,
                                                       uint16_t direction_pause_ms,
                                                       uint16_t pulse_width_ms)
{
  return brake_elapsed_ms < ((uint32_t)direction_pause_ms + pulse_width_ms);
}

static inline uint16_t R01BreakawayPulse_GetCounterDriveMs(uint16_t target_distance_adc)
{
  /* B26's ±5-count step reached its return point within about two
   * milliseconds of counter-drive; keep the longer hold for larger moves. */
  return (target_distance_adc <= 8U) ? 2U : 8U;
}

static inline uint16_t R01BreakawayPulse_GetCounterDriveMsForDirection(
    uint16_t target_distance_adc, int8_t travel_direction)
{
  uint16_t duration_ms = R01BreakawayPulse_GetCounterDriveMs(target_distance_adc);
  /* Small-step stopping needs direction-specific counter-drive. B33/B36
   * measured improvement with a longer positive-ADC counter-drive. B36's
   * fast coast trace then showed post-drive negative-ADC drift, so test one
   * additional millisecond in the negative direction too. Larger moves keep
   * their measured baseline. */
  if ((target_distance_adc <= 8U) && (travel_direction > 0))
  {
    duration_ms += 2U;
  }
  else if ((target_distance_adc <= 8U) && (travel_direction < 0))
  {
    duration_ms++;
  }
  return duration_ms;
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
