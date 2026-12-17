#ifndef LCDM_PRODUCTION_MOTION_H
#define LCDM_PRODUCTION_MOTION_H

#include <stdbool.h>
#include <stdint.h>

#include "lcdm_brake_predictor.h"
#include "lcdm_motion_phase.h"

/*
 * Opt-in adapter for the production Servo_Control_Update1ms() path.
 * Command changes arm a bounded feedback phase; invalid input clears it.
 * Product defaults remain disabled until the object and bridge are qualified.
 */
typedef struct
{
  uint32_t start_ms;
  uint16_t last_command_us;
  LcdmMotionPhase previous_phase;
  int16_t previous_duty_permille;
  uint8_t command_seeded;
  uint8_t active;
  uint8_t timed_out;
} LcdmProductionMotionState;

typedef struct
{
  LcdmMotionPhase phase;
  int16_t signed_duty_permille;
  bool active;
  bool newly_armed;
} LcdmProductionMotionOutput;

static inline void LcdmProductionMotion_Reset(LcdmProductionMotionState *state)
{
  if (state == 0) return;
  state->start_ms = 0U;
  state->last_command_us = 0U;
  state->previous_phase = LCDM_MOTION_PHASE_COAST;
  state->previous_duty_permille = 0;
  state->command_seeded = 0U;
  state->active = 0U;
  state->timed_out = 0U;
}

static inline LcdmProductionMotionOutput LcdmProductionMotion_Update(
    LcdmProductionMotionState *state,
    uint32_t now_ms,
    uint16_t command_us,
    bool input_valid,
    bool feedback_valid,
    int32_t error_q4,
    int32_t velocity_q4,
    uint16_t max_duty_permille,
    uint16_t brake_accel_q8,
    uint16_t brake_sample_count)
{
  LcdmProductionMotionOutput result = {LCDM_MOTION_PHASE_COAST, 0, false, false};
  uint16_t command_delta = 0U;
  const uint16_t arm_step_us = 20U;
  const uint16_t arm_error_q4 = 8U * 16U;
  const uint16_t hard_timeout_ms = 800U;
  const uint16_t max_velocity_q4 = 160U;
  /* The first TSSOP20 production-phase step showed that 0.5 ADC/ms was
   * treated as stationary even though the raw feedback kept coasting beyond
   * the guarded window. Use a lower stop band so measured low-speed motion
   * enters counter-drive/coast before residual position correction resumes. */
  const uint16_t stop_velocity_q4 = 2U;
  /* Start the untrained brake before an 8-count diagnostic window can be
   * consumed by filtered feedback latency and mechanical coast. */
  const uint16_t fallback_brake_distance_q4 = 48U * 16U;
  LcdmMotionPhaseInput input;
  LcdmMotionPhaseConfig config;
  uint32_t speed_q4;

  if ((state == 0) || !input_valid || (max_duty_permille < 180U))
  {
    if (state != 0)
    {
      state->active = 0U;
      state->timed_out = 0U;
      state->previous_phase = LCDM_MOTION_PHASE_COAST;
      state->previous_duty_permille = 0;
      state->command_seeded = 0U;
    }
    return result;
  }

  if (state->command_seeded == 0U)
  {
    state->last_command_us = command_us;
    state->command_seeded = 1U;
  }
  else
  {
    command_delta = (command_us >= state->last_command_us) ?
        (uint16_t)(command_us - state->last_command_us) :
        (uint16_t)(state->last_command_us - command_us);
    if (command_delta >= arm_step_us)
    {
      state->last_command_us = command_us;
      if (((error_q4 < 0) ? -(int64_t)error_q4 : (int64_t)error_q4) >= arm_error_q4)
      {
        state->start_ms = now_ms;
        state->previous_phase = LCDM_MOTION_PHASE_COAST;
        state->previous_duty_permille = 0;
        state->active = 1U;
        state->timed_out = 0U;
        result.newly_armed = true;
      }
      else
      {
        state->active = 0U;
        state->timed_out = 0U;
      }
    }
  }

  if (state->active == 0U)
  {
    result.phase = state->timed_out ? LCDM_MOTION_PHASE_TIMEOUT :
                                      LCDM_MOTION_PHASE_COAST;
    result.active = state->timed_out != 0U;
    return result;
  }

  if ((uint32_t)(now_ms - state->start_ms) >= hard_timeout_ms)
  {
    state->active = 0U;
    state->timed_out = 1U;
    result.phase = LCDM_MOTION_PHASE_TIMEOUT;
    result.active = true;
    return result;
  }

  if (!feedback_valid)
  {
    result.active = true;
    return result;
  }

  if (state->timed_out != 0U)
  {
    result.phase = LCDM_MOTION_PHASE_TIMEOUT;
    result.active = true;
    return result;
  }

  speed_q4 = (velocity_q4 < 0) ? (uint32_t)(-(int64_t)velocity_q4) :
                                 (uint32_t)velocity_q4;
  if (speed_q4 > UINT16_MAX) speed_q4 = UINT16_MAX;
  input.elapsed_ms = now_ms - state->start_ms;
  input.error_q4 = error_q4;
  input.velocity_q4 = velocity_q4;
  input.stop_distance_q4 = LcdmBrakePredictor_StoppingDistanceQ4(
      (uint16_t)speed_q4, brake_accel_q8, brake_sample_count, 8U, 8U);
  input.previous_phase = state->previous_phase;
  input.previous_signed_duty_permille = state->previous_duty_permille;
  input.feedback_valid = true;
  input.stop_model_valid = (brake_sample_count >= 8U) && (brake_accel_q8 != 0U);

  config.hard_timeout_ms = hard_timeout_ms;
  config.stop_error_band_q4 = 5U * 16U;
  config.settle_error_band_q4 = 20U * 16U;
  config.stop_velocity_band_q4 = stop_velocity_q4;
  config.max_velocity_q4 = max_velocity_q4;
  config.brake_margin_q4 = 12U * 16U;
  config.fallback_brake_distance_q4 = fallback_brake_distance_q4;
  config.max_duty_permille = (max_duty_permille > 300U) ? 300U : max_duty_permille;
  config.drive_duty_permille = config.max_duty_permille;
  config.untrained_drive_duty_permille = config.max_duty_permille;
  config.brake_duty_permille = (config.max_duty_permille > 220U) ?
                               220U : config.max_duty_permille;
  config.settle_duty_permille = 180U;
  config.approach_distance_q4 = 128U * 16U;
  config.approach_min_duty_permille =
      (config.max_duty_permille > 180U) ? 180U : config.max_duty_permille;

  {
    LcdmMotionPhaseOutput phase_output = LcdmMotionPhase_Update(&input, &config);
    if (phase_output.phase == LCDM_MOTION_PHASE_TIMEOUT ||
        phase_output.phase == LCDM_MOTION_PHASE_FAULT)
    {
      state->active = 0U;
      state->timed_out = 1U;
      result.phase = LCDM_MOTION_PHASE_TIMEOUT;
      result.active = true;
      return result;
    }
    if (phase_output.phase == LCDM_MOTION_PHASE_REVERSE_BRAKE &&
        phase_output.signed_duty_permille != 0)
    {
      uint16_t abs_duty = (phase_output.signed_duty_permille < 0) ?
          (uint16_t)(-(int32_t)phase_output.signed_duty_permille) :
          (uint16_t)phase_output.signed_duty_permille;
      if (abs_duty < 180U)
      {
        phase_output.signed_duty_permille =
            (phase_output.signed_duty_permille < 0) ? -180 : 180;
      }
    }
    else if (phase_output.phase == LCDM_MOTION_PHASE_SETTLE &&
             phase_output.signed_duty_permille != 0)
    {
      uint16_t abs_duty = (phase_output.signed_duty_permille < 0) ?
          (uint16_t)(-(int32_t)phase_output.signed_duty_permille) :
          (uint16_t)phase_output.signed_duty_permille;
      if (abs_duty < 180U)
      {
        phase_output.signed_duty_permille =
            (phase_output.signed_duty_permille < 0) ? -180 : 180;
      }
    }
    state->previous_phase = phase_output.phase;
    state->previous_duty_permille = phase_output.signed_duty_permille;
    if ((phase_output.phase == LCDM_MOTION_PHASE_COAST) &&
        (phase_output.signed_duty_permille == 0))
    {
      state->active = 0U;
    }
    result.phase = phase_output.phase;
    result.signed_duty_permille = phase_output.signed_duty_permille;
    result.active = true;
  }
  return result;
}

#endif
