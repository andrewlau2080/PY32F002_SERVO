#ifndef SERVO_ADC_RAIL_GUARD_H
#define SERVO_ADC_RAIL_GUARD_H

#include <stdint.h>

#define SERVO_ADC_RAIL_LOW_COUNT       4U
#define SERVO_ADC_RAIL_HIGH_COUNT      4091U
#define SERVO_ADC_RAIL_TRIP_SAMPLES    3U
#define SERVO_ADC_RAIL_RECOVER_SAMPLES 8U
#define SERVO_ADC_RAIL_MAX_AGE_MS      4U

typedef struct
{
  uint32_t last_sample_ms;
  uint8_t sample_seeded;
  uint8_t consecutive_rail_samples;
  uint8_t consecutive_healthy_samples;
  uint8_t fault_latched;
} ServoAdcRailGuardState;

typedef enum
{
  SERVO_ADC_RAIL_OK = 0,
  SERVO_ADC_RAIL_FAULT_ACTIVE,
  SERVO_ADC_RAIL_RECOVERED
} ServoAdcRailGuardResult;

static inline void ServoAdcRailGuard_Reset(ServoAdcRailGuardState *state)
{
  if (state == 0) return;
  state->last_sample_ms = 0U;
  state->sample_seeded = 0U;
  state->consecutive_rail_samples = 0U;
  state->consecutive_healthy_samples = 0U;
  state->fault_latched = 0U;
}

/* Trip after three distinct near-rail samples. A stale sample also trips;
 * eight fresh in-range samples are required before releasing the latch. */
static inline ServoAdcRailGuardResult ServoAdcRailGuard_Update(
    ServoAdcRailGuardState *state,
    uint32_t now_ms,
    uint16_t raw_adc,
    uint32_t sample_ms)
{
  uint32_t sample_age_ms;
  uint32_t sample_gap_ms;
  uint8_t near_rail;

  if (state == 0) return SERVO_ADC_RAIL_FAULT_ACTIVE;
  sample_age_ms = now_ms - sample_ms;
  if (sample_age_ms > SERVO_ADC_RAIL_MAX_AGE_MS)
  {
    state->fault_latched = 1U;
    state->consecutive_healthy_samples = 0U;
    return SERVO_ADC_RAIL_FAULT_ACTIVE;
  }

  if ((state->sample_seeded != 0U) &&
      (sample_ms == state->last_sample_ms))
  {
    return (state->fault_latched != 0U) ? SERVO_ADC_RAIL_FAULT_ACTIVE :
                                         SERVO_ADC_RAIL_OK;
  }

  sample_gap_ms = (state->sample_seeded != 0U) ?
      (sample_ms - state->last_sample_ms) : 1U;
  state->last_sample_ms = sample_ms;
  state->sample_seeded = 1U;
  if ((sample_gap_ms == 0U) ||
      (sample_gap_ms > SERVO_ADC_RAIL_MAX_AGE_MS))
  {
    state->consecutive_rail_samples = 0U;
    state->consecutive_healthy_samples = 0U;
  }

  near_rail = (raw_adc <= SERVO_ADC_RAIL_LOW_COUNT) ||
              (raw_adc >= SERVO_ADC_RAIL_HIGH_COUNT);
  if (near_rail != 0U)
  {
    state->consecutive_healthy_samples = 0U;
    if (state->consecutive_rail_samples < SERVO_ADC_RAIL_TRIP_SAMPLES)
    {
      state->consecutive_rail_samples++;
    }
    if (state->consecutive_rail_samples >= SERVO_ADC_RAIL_TRIP_SAMPLES)
    {
      state->fault_latched = 1U;
    }
  }
  else
  {
    state->consecutive_rail_samples = 0U;
    if (state->fault_latched != 0U)
    {
      if (state->consecutive_healthy_samples < SERVO_ADC_RAIL_RECOVER_SAMPLES)
      {
        state->consecutive_healthy_samples++;
      }
      if (state->consecutive_healthy_samples >= SERVO_ADC_RAIL_RECOVER_SAMPLES)
      {
        state->fault_latched = 0U;
        state->consecutive_healthy_samples = 0U;
        return SERVO_ADC_RAIL_RECOVERED;
      }
    }
  }

  return (state->fault_latched != 0U) ? SERVO_ADC_RAIL_FAULT_ACTIVE :
                                       SERVO_ADC_RAIL_OK;
}

#endif
