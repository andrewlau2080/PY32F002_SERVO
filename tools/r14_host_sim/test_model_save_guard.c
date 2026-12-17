#include <stdio.h>
#include <string.h>

#include "servo_model_save_guard.h"

static unsigned failures;

static void check(const char *name, bool pass)
{
  printf("%s: %s\n", pass ? "PASS" : "FAIL", name);
  if (!pass) failures++;
}

static ServoModelSaveGuardEvidence evidence(uint32_t now_ms)
{
  ServoModelSaveGuardEvidence value = {0};
  value.now_ms = now_ms;
  value.feedback_adc = 2000U;
  value.input_valid = true;
  value.feedback_valid = true;
  value.vdd_healthy = true;
  value.fault_free = true;
  value.bridge_coasted = true;
  value.maintenance_window = true;
  return value;
}

static ServoLearnedModel model(void)
{
  ServoLearnedModel value;
  memset(&value, 0, sizeof(value));
  value.model_id = 11U;
  value.profile_id = 3U;
  value.calibration_fingerprint = 0xA1234567UL;
  value.reference_motor_supply_mv = 5000U;
  value.confidence_permille = 700U;
  value.motion_sample_count = 32U;
  value.brake_sample_count = 12U;
  value.successful_move_count = 4U;
  value.speed_gain_q8_forward = 256U;
  value.speed_gain_q8_reverse = 256U;
  value.brake_accel_q8_forward = 180U;
  value.brake_accel_q8_reverse = 160U;
  value.mean_abs_stop_error_count = 8U;
  value.p95_overshoot_count = 16U;
  value.mean_settle_time_ms = 100U;
  return value;
}

static void seed_and_stabilize(ServoModelSaveGuardState *state,
                               ServoModelSaveGuardEvidence *sample,
                               uint32_t start_ms)
{
  *sample = evidence(start_ms);
  (void)ServoModelSaveGuard_Update(state, sample, NULL, NULL, false);
  for (uint32_t elapsed = 1U;
       elapsed <= SERVO_MODEL_SAVE_STATIONARY_MS; ++elapsed)
  {
    sample->now_ms = start_ms + elapsed;
    (void)ServoModelSaveGuard_Update(state, sample, NULL, NULL, false);
  }
}

int main(void)
{
  ServoModelSaveGuardState state;
  ServoModelSaveGuardEvidence sample;
  ServoLearnedModel candidate = model();
  ServoLearnedModel saved = model();
  ServoModelSaveGuard_Reset(&state);
  sample = evidence(100U);
  check("first healthy sample only seeds stationary timer",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));
  for (uint32_t t = 101U; t <= 1100U; ++t)
  {
    sample.now_ms = t;
    (void)ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false);
  }
  sample.now_ms = 1101U;
  check("permission is required after stationary dwell",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));
  sample.explicit_permission = true;
  sample.now_ms = 1102U;
  check("one explicit permission edge grants one qualified save",
        ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));
  sample.now_ms++;
  check("permission cannot grant a second save in the same boot",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));

  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 2000U);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("long stationary dwell then permission permits initial model",
        ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));

  ServoModelSaveGuard_Reset(&state);
  sample = evidence(3000U);
  sample.explicit_permission = true;
  (void)ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false);
  for (uint32_t t = 3001U; t <= 4000U; ++t)
  {
    sample.now_ms = t;
    (void)ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false);
  }
  sample.now_ms = 4001U;
  check("permission held from before dwell is not treated as fresh approval",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));
  sample.explicit_permission = false;
  sample.now_ms++;
  (void)ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("fresh permission edge after dwell grants save",
        ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));

  const unsigned unsafe_count = 6U;
  for (unsigned i = 0U; i < unsafe_count; ++i)
  {
    ServoModelSaveGuard_Reset(&state);
    seed_and_stabilize(&state, &sample, 5000U + i * 2000U);
    sample.explicit_permission = false;
    sample.now_ms++;
    (void)ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false);
    sample.now_ms++;
    switch (i)
    {
      case 0: sample.input_valid = false; break;
      case 1: sample.feedback_valid = false; break;
      case 2: sample.vdd_healthy = false; break;
      case 3: sample.fault_free = false; break;
      case 4: sample.bridge_coasted = false; break;
      default: sample.maintenance_window = false; break;
    }
    (void)ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false);
    sample.input_valid = true;
    sample.feedback_valid = true;
    sample.vdd_healthy = true;
    sample.fault_free = true;
    sample.bridge_coasted = true;
    sample.maintenance_window = true;
    sample.explicit_permission = true;
    sample.now_ms++;
    check("unsafe evidence resets stillness and denies save",
          !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));
  }

  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 20000U);
  sample.applied_duty_permille = 1;
  sample.explicit_permission = true;
  sample.now_ms++;
  check("nonzero software output denies save",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));

  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 22000U);
  sample.feedback_adc = 2002U;
  sample.now_ms++;
  (void)ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("feedback motion restarts stillness dwell",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));

  ServoModelSaveGuard_Reset(&state);
  sample = evidence(24000U);
  (void)ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false);
  sample.now_ms += SERVO_MODEL_SAVE_MAX_SAMPLE_GAP_MS + 1U;
  (void)ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("stale sample gap restarts stillness dwell",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));

  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 26000U);
  candidate.confidence_permille = SERVO_MODEL_SAVE_MIN_CONFIDENCE - 1U;
  sample.explicit_permission = true;
  sample.now_ms++;
  check("low confidence candidate denied",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));
  candidate = model();
  candidate.brake_sample_count = SERVO_MODEL_SAVE_MIN_BRAKE_SAMPLES - 1U;
  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 28000U);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("insufficient direction brake samples denied",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));

  candidate = model();
  candidate.motion_sample_count = SERVO_MODEL_SAVE_MIN_MOTION_SAMPLES - 1U;
  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 38000U);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("insufficient motion samples denied",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));
  candidate = model();
  candidate.successful_move_count = SERVO_MODEL_SAVE_MIN_SUCCESSFUL_MOVES - 1U;
  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 40000U);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("too few successful moves denied",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));
  candidate = model();
  candidate.reference_motor_supply_mv = 0U;
  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 42000U);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("unknown motor supply identity denied",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));

  candidate = model();
  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 30000U);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("unchanged saved model is not rewritten",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, &saved, true));
  candidate.confidence_permille += SERVO_MODEL_SAVE_MIN_CONFIDENCE_GAIN - 1U;
  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 32000U);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("sub-threshold confidence change is not persisted",
        !ServoModelSaveGuard_Update(&state, &sample, &candidate, &saved, true));
  candidate.confidence_permille++;
  ServoModelSaveGuard_Reset(&state);
  seed_and_stabilize(&state, &sample, 34000U);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("material confidence improvement can be persisted",
        ServoModelSaveGuard_Update(&state, &sample, &candidate, &saved, true));
  candidate = model();
  candidate.mean_abs_stop_error_count -= SERVO_MODEL_SAVE_MIN_ERROR_IMPROVEMENT;
  check("material stop-error improvement is recognized",
        ServoModelSaveGuard_HasMaterialImprovement(&candidate, &saved));
  candidate = model();
  candidate.model_id++;
  check("different model identity cannot overwrite active profile",
        !ServoModelSaveGuard_HasMaterialImprovement(&candidate, &saved));

  ServoModelSaveGuard_Reset(&state);
  uint32_t wrap_start = UINT32_MAX - 500U;
  seed_and_stabilize(&state, &sample, wrap_start);
  sample.explicit_permission = true;
  sample.now_ms++;
  check("stationary dwell works across millisecond tick wrap",
        ServoModelSaveGuard_Update(&state, &sample, &candidate, NULL, false));

  printf("Model-save guard checks: %s (%u failures)\n",
         failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
