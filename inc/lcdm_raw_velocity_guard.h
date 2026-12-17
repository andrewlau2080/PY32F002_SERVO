#ifndef LCDM_RAW_VELOCITY_GUARD_H
#define LCDM_RAW_VELOCITY_GUARD_H

#include <stdbool.h>
#include <stdint.h>

#define LCDM_RAW_VELOCITY_MAX_SAMPLE_GAP_MS 4U
#define LCDM_RAW_VELOCITY_MIN_DELTA_ADC     2U

typedef struct
{
  uint32_t sample_ms;
  uint16_t raw_adc;
  int16_t velocity_q4;
  uint8_t seeded;
  uint8_t direction_history;
} LcdmRawVelocityGuard;

static inline void LcdmRawVelocityGuard_Reset(LcdmRawVelocityGuard *state)
{
  if (state == 0) return;
  state->sample_ms = 0U;
  state->raw_adc = 0U;
  state->velocity_q4 = 0;
  state->seeded = 0U;
  state->direction_history = 0U;
}

static inline int32_t LcdmRawVelocityGuard_Abs(int16_t value)
{
  return (value < 0) ? -(int32_t)value : (int32_t)value;
}

/* Prefer raw aggregate velocity only when two of the latest three distinct,
 * fresh ADC batches move by at least two counts in the same direction. This
 * prevents one trimmed-ADC excursion from inflating predicted stopping
 * distance, while allowing raw motion to outrun the lagging IIR estimate. */
static inline bool LcdmRawVelocityGuard_Update(
    LcdmRawVelocityGuard *state,
    uint32_t now_ms,
    uint32_t raw_sample_ms,
    uint16_t raw_adc,
    int16_t filtered_velocity_q4,
    bool sample_valid,
    int16_t *selected_velocity_q4,
    bool *raw_velocity_selected)
{
  uint32_t age_ms;
  uint8_t positive_votes;
  uint8_t negative_votes;
  int8_t voted_direction;

  if ((selected_velocity_q4 == 0) || (raw_velocity_selected == 0)) return false;
  *selected_velocity_q4 = filtered_velocity_q4;
  *raw_velocity_selected = false;
  if ((state == 0) || !sample_valid)
  {
    LcdmRawVelocityGuard_Reset(state);
    return false;
  }

  age_ms = now_ms - raw_sample_ms;
  if (age_ms > LCDM_RAW_VELOCITY_MAX_SAMPLE_GAP_MS)
  {
    LcdmRawVelocityGuard_Reset(state);
    return false;
  }

  if (state->seeded == 0U)
  {
    state->sample_ms = raw_sample_ms;
    state->raw_adc = raw_adc;
    state->velocity_q4 = 0;
    state->direction_history = 0U;
    state->seeded = 1U;
    return true;
  }

  uint32_t dt_ms = raw_sample_ms - state->sample_ms;
  if (dt_ms > LCDM_RAW_VELOCITY_MAX_SAMPLE_GAP_MS)
  {
    state->sample_ms = raw_sample_ms;
    state->raw_adc = raw_adc;
    state->velocity_q4 = 0;
    state->direction_history = 0U;
    return true;
  }
  if (dt_ms != 0U)
  {
    int32_t delta_adc = (int32_t)raw_adc - (int32_t)state->raw_adc;
    int8_t sample_direction = 0;
    if (delta_adc >= (int32_t)LCDM_RAW_VELOCITY_MIN_DELTA_ADC)
      sample_direction = 1;
    else if (delta_adc <= -(int32_t)LCDM_RAW_VELOCITY_MIN_DELTA_ADC)
      sample_direction = -1;

    if (sample_direction > 0)
      state->direction_history = (uint8_t)(((state->direction_history << 2U) | 1U) & 0x3FU);
    else if (sample_direction < 0)
      state->direction_history = (uint8_t)(((state->direction_history << 2U) | 2U) & 0x3FU);
    else
      state->direction_history = (uint8_t)((state->direction_history << 2U) & 0x3FU);

    int32_t raw_velocity = (delta_adc * 16) / (int32_t)dt_ms;
    if (raw_velocity > INT16_MAX) raw_velocity = INT16_MAX;
    if (raw_velocity < INT16_MIN) raw_velocity = INT16_MIN;
    state->velocity_q4 = (int16_t)raw_velocity;
    state->sample_ms = raw_sample_ms;
    state->raw_adc = raw_adc;
  }

  positive_votes = (uint8_t)(((state->direction_history & 0x03U) == 1U) +
      (((state->direction_history >> 2U) & 0x03U) == 1U) +
      (((state->direction_history >> 4U) & 0x03U) == 1U));
  negative_votes = (uint8_t)(((state->direction_history & 0x03U) == 2U) +
      (((state->direction_history >> 2U) & 0x03U) == 2U) +
      (((state->direction_history >> 4U) & 0x03U) == 2U));
  voted_direction = (positive_votes >= 2U) ? 1 :
                    ((negative_votes >= 2U) ? -1 : 0);

  if ((voted_direction != 0) &&
      ((state->velocity_q4 > 0) == (voted_direction > 0)) &&
      (LcdmRawVelocityGuard_Abs(state->velocity_q4) >
       LcdmRawVelocityGuard_Abs(filtered_velocity_q4)))
  {
    *selected_velocity_q4 = state->velocity_q4;
    *raw_velocity_selected = true;
  }
  return true;
}

#endif
