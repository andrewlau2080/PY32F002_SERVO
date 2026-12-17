#ifndef SERVO_MODEL_SAVE_GUARD_H
#define SERVO_MODEL_SAVE_GUARD_H

#include <stdbool.h>
#include <stdint.h>

#include "servo_model_store.h"

/* Conservative initial policy. A product integration must source each evidence
 * field from the production controller and board-specific supply monitor. */
#define SERVO_MODEL_SAVE_STATIONARY_MS          1000U
#define SERVO_MODEL_SAVE_MAX_SAMPLE_GAP_MS      4U
#define SERVO_MODEL_SAVE_MAX_FEEDBACK_DELTA_ADC 1U
#define SERVO_MODEL_SAVE_MIN_CONFIDENCE         600U
#define SERVO_MODEL_SAVE_MIN_MOTION_SAMPLES     16U
#define SERVO_MODEL_SAVE_MIN_BRAKE_SAMPLES      8U
#define SERVO_MODEL_SAVE_MIN_SUCCESSFUL_MOVES   3U
#define SERVO_MODEL_SAVE_MIN_CONFIDENCE_GAIN    50U
#define SERVO_MODEL_SAVE_MIN_ERROR_IMPROVEMENT   4U
#define SERVO_MODEL_SAVE_MIN_SETTLE_IMPROVEMENT 25U

typedef struct
{
  uint32_t stationary_since_ms;
  uint32_t last_sample_ms;
  uint16_t last_feedback_adc;
  uint8_t sample_seeded;
  uint8_t permission_was_high;
  uint8_t save_consumed;
} ServoModelSaveGuardState;

typedef struct
{
  uint32_t now_ms;
  uint16_t feedback_adc;
  int16_t applied_duty_permille;
  bool input_valid;
  bool feedback_valid;
  bool vdd_healthy;
  bool fault_free;
  bool bridge_coasted;
  bool maintenance_window;
  bool explicit_permission;
} ServoModelSaveGuardEvidence;

static inline void ServoModelSaveGuard_Reset(ServoModelSaveGuardState *state)
{
  if (state == 0) return;
  state->stationary_since_ms = 0U;
  state->last_sample_ms = 0U;
  state->last_feedback_adc = 0U;
  state->sample_seeded = 0U;
  state->permission_was_high = 0U;
  state->save_consumed = 0U;
}

static inline bool ServoModelSaveGuard_ModelQualified(const ServoLearnedModel *model)
{
  return (model != 0) &&
      (model->model_id != 0U) &&
      (model->profile_id != 0U) &&
      (model->calibration_fingerprint != 0U) &&
      (model->reference_motor_supply_mv != 0U) &&
      (model->confidence_permille >= SERVO_MODEL_SAVE_MIN_CONFIDENCE) &&
      (model->motion_sample_count >= SERVO_MODEL_SAVE_MIN_MOTION_SAMPLES) &&
      (model->brake_sample_count >= SERVO_MODEL_SAVE_MIN_BRAKE_SAMPLES) &&
      (model->successful_move_count >= SERVO_MODEL_SAVE_MIN_SUCCESSFUL_MOVES) &&
      (model->speed_gain_q8_forward != 0U) &&
      (model->speed_gain_q8_reverse != 0U) &&
      (model->brake_accel_q8_forward != 0U) &&
      (model->brake_accel_q8_reverse != 0U);
}

static inline bool ServoModelSaveGuard_HasMaterialImprovement(
    const ServoLearnedModel *candidate,
    const ServoLearnedModel *saved_model)
{
  if ((candidate == 0) || (saved_model == 0)) return false;
  if ((candidate->model_id != saved_model->model_id) ||
      (candidate->profile_id != saved_model->profile_id) ||
      (candidate->calibration_fingerprint != saved_model->calibration_fingerprint) ||
      (candidate->reference_motor_supply_mv != saved_model->reference_motor_supply_mv))
  {
    return false;
  }

  return ((candidate->confidence_permille >=
           (uint32_t)saved_model->confidence_permille +
               SERVO_MODEL_SAVE_MIN_CONFIDENCE_GAIN) ||
          ((uint32_t)candidate->mean_abs_stop_error_count +
               SERVO_MODEL_SAVE_MIN_ERROR_IMPROVEMENT <=
               saved_model->mean_abs_stop_error_count) ||
          ((uint32_t)candidate->p95_overshoot_count +
               SERVO_MODEL_SAVE_MIN_ERROR_IMPROVEMENT <=
               saved_model->p95_overshoot_count) ||
          ((uint32_t)candidate->mean_settle_time_ms +
               SERVO_MODEL_SAVE_MIN_SETTLE_IMPROVEMENT <=
               saved_model->mean_settle_time_ms));
}

/* Returns one authorization edge per boot after continuous safe stillness.
 * The caller must invoke ServoModelSaveGuard_Reset() at startup and consume a
 * true result immediately with Servo_ModelStore_Save(). */
static inline bool ServoModelSaveGuard_Update(
    ServoModelSaveGuardState *state,
    const ServoModelSaveGuardEvidence *evidence,
    const ServoLearnedModel *candidate,
    const ServoLearnedModel *saved_model,
    bool saved_model_valid)
{
  bool permission_edge;
  bool stationary_safe;

  if ((state == 0) || (evidence == 0)) return false;
  permission_edge = evidence->explicit_permission &&
                    (state->permission_was_high == 0U);
  state->permission_was_high = evidence->explicit_permission ? 1U : 0U;

  stationary_safe = evidence->input_valid && evidence->feedback_valid &&
      evidence->vdd_healthy && evidence->fault_free && evidence->bridge_coasted &&
      evidence->maintenance_window && (evidence->applied_duty_permille == 0);
  if (!stationary_safe)
  {
    state->sample_seeded = 0U;
    return false;
  }

  if (state->sample_seeded == 0U)
  {
    state->stationary_since_ms = evidence->now_ms;
    state->last_sample_ms = evidence->now_ms;
    state->last_feedback_adc = evidence->feedback_adc;
    state->sample_seeded = 1U;
    return false;
  }

  uint32_t sample_gap_ms = evidence->now_ms - state->last_sample_ms;
  uint16_t feedback_delta = (evidence->feedback_adc >= state->last_feedback_adc) ?
      (uint16_t)(evidence->feedback_adc - state->last_feedback_adc) :
      (uint16_t)(state->last_feedback_adc - evidence->feedback_adc);
  state->last_sample_ms = evidence->now_ms;
  state->last_feedback_adc = evidence->feedback_adc;
  if ((sample_gap_ms == 0U) ||
      (sample_gap_ms > SERVO_MODEL_SAVE_MAX_SAMPLE_GAP_MS) ||
      (feedback_delta > SERVO_MODEL_SAVE_MAX_FEEDBACK_DELTA_ADC))
  {
    state->stationary_since_ms = evidence->now_ms;
    return false;
  }

  if ((state->save_consumed != 0U) || !permission_edge ||
      ((uint32_t)(evidence->now_ms - state->stationary_since_ms) <
           SERVO_MODEL_SAVE_STATIONARY_MS) ||
      !ServoModelSaveGuard_ModelQualified(candidate))
  {
    return false;
  }

  if (saved_model_valid &&
      !ServoModelSaveGuard_HasMaterialImprovement(candidate, saved_model))
  {
    return false;
  }

  state->save_consumed = 1U;
  return true;
}

#endif
