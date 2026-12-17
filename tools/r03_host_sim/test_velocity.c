#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "servo_control.h"
#include "servo_params.h"
#include "lcdm_motion_phase.h"
#include "lcdm_production_motion.h"
#include "lcdm_raw_velocity_guard.h"

static ServoParams params;
static uint32_t now_ms;
static uint16_t feedback = 2000U;
static uint16_t raw_feedback = 2000U;
static uint32_t raw_sample_ms;
static uint16_t command_us = 1500U;
static bool input_valid = true;
static bool vdd_below;
static int16_t measured_velocity, duty;
static bool measured_valid;
static unsigned failures;
volatile uint16_t g_servo_adaptive_brake_accel_q8_forward;
volatile uint16_t g_servo_adaptive_brake_accel_q8_reverse;
volatile uint16_t g_servo_adaptive_brake_samples_forward;
volatile uint16_t g_servo_adaptive_brake_samples_reverse;

uint32_t HAL_GetTick(void) { return now_ms; }
const ServoParams *Servo_Params_Get(void) { return &params; }
bool Servo_Params_FlagEnabled(uint32_t f) { return (params.flags & f) != 0U; }
bool PWM_Input_IsFresh(void) { return input_valid; }
uint16_t PWM_Input_GetCommandUs(void) { return command_us; }
uint16_t ADC_Feedback_UpdateFiltered(void) { return feedback; }
uint16_t ADC_Feedback_GetFiltered(void) { return feedback; }
uint16_t ADC_Feedback_GetRaw(void) { return raw_feedback; }
uint32_t ADC_Feedback_GetRawSampleMs(void) { return raw_sample_ms; }
bool ADC_Feedback_IsVddBelow(uint16_t nominal_mv, uint16_t warn_drop_mv,
                             uint32_t max_age_ms)
{ (void)nominal_mv; (void)warn_drop_mv; (void)max_age_ms; return vdd_below; }
void HBridge_SetFrequency(uint16_t f) { (void)f; }
void HBridge_SetSignedDuty(int16_t d) { duty = d; }
void HBridge_Coast(void) { duty = 0; }
void HBridge_Brake(void) { duty = 0; }
int16_t HBridge_GetDuty(void) { return duty; }
void Servo_Adaptive_Update(uint32_t time_ms, int16_t velocity_q4, int16_t output, bool valid)
{ (void)time_ms; (void)output; measured_velocity = velocity_q4; measured_valid = valid; }

static void check(const char *name, int actual, int expected)
{
  int pass = actual == expected;
  printf("%s: %s (actual=%d expected=%d)\n", pass ? "PASS" : "FAIL", name, actual, expected);
  if (!pass) failures++;
}
static void run(uint32_t time_ms, uint16_t position, bool valid)
{ now_ms = time_ms; feedback = position; raw_feedback = 2000U; raw_sample_ms = time_ms; input_valid = valid; Servo_Control_Update1ms(); }
#if BOARD_TSSOP20_DEBUG_PINS
static void run_with_raw_at(uint32_t time_ms, uint16_t position, uint16_t raw,
                            uint32_t sample_ms, bool valid)
{ now_ms = time_ms; feedback = position; raw_feedback = raw; raw_sample_ms = sample_ms; input_valid = valid; Servo_Control_Update1ms(); }
static void run_with_raw(uint32_t time_ms, uint16_t position, uint16_t raw,
                         bool valid)
{ run_with_raw_at(time_ms, position, raw, time_ms, valid); }
#endif

int main(void)
{
  params.pulse_lower_us = 500U; params.pulse_center_us = 1500U; params.pulse_high_us = 2500U;
  params.adc_min_count = 600U; params.adc_center_count = 2048U; params.adc_max_count = 3495U;
  params.max_duty = 1000U; params.forward_speed_q8 = 256U; params.reverse_speed_q8 = 256U;
  now_ms = 1000U; feedback = 2000U; Servo_Control_Init();
  run(1000U, 2000U, true);
  check("first position establishes baseline", measured_valid, false);
  run(1001U, 2002U, true);
  check("+2 counts in 1 ms", measured_velocity, 32);
  check("1 ms interval accepted", measured_valid, true);
  run(1003U, 2006U, true);
  check("+4 counts in 2 ms", measured_velocity, 32);
  check("2 ms interval accepted", measured_valid, true);
  run(1007U, 2002U, true);
  check("-4 counts in 4 ms", measured_velocity, -16);
  run(1007U, 2006U, true);
  check("same millisecond rejected", measured_valid, false);
  run(1008U, 2008U, true);
  check("same-tick position retained for next interval", measured_velocity, 96);
  check("next valid interval accepted", measured_valid, true);
  run(1015U, 2015U, true);
  check("gap above 4 ms rejected", measured_valid, false);
  run(1016U, 2014U, true);
  check("velocity reseeded after long gap", measured_velocity, -16);
  check("first short interval after gap accepted", measured_valid, true);
  run(1017U, 2015U, false);
  check("invalid input freezes model sample", measured_valid, false);
  run(1018U, 2016U, true);
  check("input recovery reseeds velocity", measured_valid, false);
  run(1019U, 2017U, true);
  check("velocity resumes after input recovery", measured_velocity, 16);
  check("recovered interval accepted", measured_valid, true);
  now_ms = 0xFFFFFFFEU; feedback = 2000U; input_valid = true; Servo_Control_Init();
  run(0xFFFFFFFEU, 2000U, true);
  run(0U, 2004U, true);
  check("tick wrap with 2 ms interval", measured_velocity, 32);
  check("tick wrap interval accepted", measured_valid, true);
  now_ms = 100U; feedback = 0U; Servo_Control_Init();
  run(100U, 0U, true);
  run(101U, 4095U, true);
  check("positive full-scale velocity saturates", measured_velocity, 32767);
  run(102U, 0U, true);
  check("negative full-scale velocity saturates", measured_velocity, -32768);
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
  {
    const LcdmMotionPhaseConfig low_speed_config = {
      800U, 80U, 320U, 2U, 160U, 192U, 512U,
      300U, 300U, 120U, 220U, 180U, 320U, 60U
    };
    LcdmMotionPhaseInput low_speed_input = {
      10U, 80, 8, 0U, LCDM_MOTION_PHASE_COAST, 0, true, false
    };
    LcdmMotionPhaseOutput low_speed_output =
        LcdmMotionPhase_Update(&low_speed_input, &low_speed_config);
    check("0.5 ADC/ms remains moving above the 0.125 ADC/ms stop band",
          low_speed_output.phase == LCDM_MOTION_PHASE_REVERSE_BRAKE &&
          low_speed_output.signed_duty_permille < 0, 1);
  }
  {
    LcdmProductionMotionState motion_state;
    LcdmProductionMotionOutput motion_output;
    LcdmProductionMotion_Reset(&motion_state);
    (void)LcdmProductionMotion_Update(&motion_state, 0U, 1500U, true, true,
                                      0, 0, 220U, 0U, 0U);
    motion_output = LcdmProductionMotion_Update(
        &motion_state, 1U, 1520U, true, true, 40 * 16, 16,
        220U, 0U, 0U);
    check("untrained braking starts within the 48-count fallback window",
          motion_output.phase == LCDM_MOTION_PHASE_REVERSE_BRAKE &&
          motion_output.signed_duty_permille == -180, 1);
  }
  {
    LcdmProductionMotionState motion_state;
    LcdmProductionMotionOutput motion_output;
    LcdmProductionMotion_Reset(&motion_state);
    (void)LcdmProductionMotion_Update(&motion_state, 0U, 1500U, true, true,
                                      0, 0, 220U, 0U, 0U);
    motion_output = LcdmProductionMotion_Update(
        &motion_state, 1U, 1510U, true, true, 14 * 16, 0,
        220U, 0U, 0U);
    check("10-us command change stays below production planner arm threshold",
          motion_output.active, 0);
    motion_output = LcdmProductionMotion_Update(
        &motion_state, 2U, 1520U, true, true, 28 * 16, 0,
        220U, 0U, 0U);
    check("planner arms when accumulated command reaches 20 us",
          motion_output.active && motion_output.newly_armed, 1);
  }
  command_us = 1500U;
  now_ms = 2000U; feedback = 2000U; input_valid = true;
  params.reverse_pause_ms = 0U;
  Servo_Control_Init();
  run(2000U, 2000U, true);
  command_us = 2000U;
  run(2001U, 2000U, true);
  check("production phase arms on a meaningful command edge",
        duty > 0 && duty <= 300, 1);
  vdd_below = true;
  run(2002U, 2000U, true);
  check("VDD-low fault reports the production low-voltage state",
        Servo_Control_GetStatus().state, SERVO_STATE_VDD_LOW);
  check("VDD-low fault immediately coasts an active production phase", duty, 0);
  vdd_below = false;
  run(2003U, 2000U, true);
  check("VDD recovery does not resume the cancelled motion phase", duty, 0);
  command_us = 1500U;
  now_ms = 2004U;
  Servo_Control_Init();
  run(2004U, 2000U, true);
  command_us = 2000U;
  run(2005U, 2000U, true);
  run(2006U, 3506U, true);
  run(2007U, 3516U, true);
  check("production phase requests bounded counter-drive near target",
        duty < 0 && duty >= -220, 1);
  command_us = 1500U;
  params.reverse_pause_ms = 8U;
  now_ms = 2100U; feedback = 2000U; Servo_Control_Init();
  run(2100U, 2000U, true);
  command_us = 2000U;
  run(2101U, 2000U, true);
  run(2102U, 3506U, true);
  run(2103U, 3516U, true);
  check("production phase reverse request coasts during configured deadtime",
        duty, 0);
  for (uint32_t t = 2104U; t <= 2112U; ++t)
    run(t, 3516U, true);
  check("production phase applies counter-drive only after reverse deadtime",
        duty < 0 && duty >= -300, 1);
  params.reverse_pause_ms = 0U;
  command_us = 1500U;
  now_ms = 5000U;
  feedback = (uint16_t)(Servo_Control_MapPulseToAdc(2000U) - 25U);
  Servo_Control_Init();
  run(5000U, feedback, true);
  command_us = 2000U;
  run(5001U, feedback, true);
  feedback = (uint16_t)(Servo_Control_MapPulseToAdc(2000U) - 24U);
  run(5002U, feedback, true);
  check("low-speed counter-drive meets the 180-permille bridge gate",
        duty == -180, 1);
#if defined(SERVO_ENABLE_LCDM_PRODUCTION_PHASE) && SERVO_ENABLE_LCDM_PRODUCTION_PHASE
  command_us = 1500U;
  params.reverse_pause_ms = 0U;
  now_ms = 8000U; feedback = 2030U; raw_feedback = 2030U;
  Servo_Control_Init();
  run_with_raw_at(8000U, 2030U, 2030U, 8000U, true);
  command_us = 1520U;
  run_with_raw_at(8001U, 2030U, 2030U, 8001U, true);
  run_with_raw_at(8002U, 2030U, 2033U, 8002U, true);
  check("one raw sample alone does not initiate phase braking", duty > 0, 1);
  run_with_raw_at(8003U, 2030U, 2036U, 8003U, true);
  check("confirmed raw speed initiates phase braking before filtered motion",
        duty < 0, 1);
#endif
  input_valid = false;
  run(2008U, 3516U, false);
  check("input loss cancels phase output and coasts", duty == 0, 1);
  input_valid = true;
  command_us = 1500U;
  now_ms = 3000U; feedback = 2000U;
  Servo_Control_Init();
  run(3000U, 2000U, true);
  command_us = 2000U;
  run(3001U, 2000U, true);
  for (uint32_t t = 3002U; t <= 3801U; ++t)
    run(t, 2000U, true);
  check("phase timeout fails closed with zero output",
        duty == 0 && Servo_Control_GetStatus().state == SERVO_STATE_STALL_PROTECT, 1);
  check("phase timeout invalidates the adaptive learner sample", measured_valid, false);
  check("phase timeout clears stale position error",
        Servo_Control_GetStatus().error_adc, 0);
  check("phase timeout publishes current feedback as safe target",
        Servo_Control_GetStatus().target_adc, feedback);

  command_us = 1500U;
  now_ms = 6000U; feedback = 2000U; raw_feedback = 2000U;
  Servo_Control_Init();
  run(6000U, 2000U, true);
  command_us = 2000U;
  run(6001U, 2000U, true);
  run_with_raw(6002U, 2000U, 4095U, true);
  run_with_raw(6003U, 2000U, 4095U, true);
  run_with_raw(6004U, 2000U, 4095U, true);
  check("three distinct ADC rail batches latch ADC fault and coast",
        duty == 0 && Servo_Control_GetStatus().state == SERVO_STATE_ADC_FAULT, 1);
  check("ADC rail trip invalidates learner and publishes fault target",
        !measured_valid && Servo_Control_GetStatus().error_adc == 0 &&
        Servo_Control_GetStatus().target_adc == 2000U, 1);
  for (uint32_t t = 6005U; t < 6013U; ++t)
  {
    run_with_raw(t, 2000U, 2000U, true);
    check("ADC fault remains latched before eight healthy batches",
          duty == 0 && Servo_Control_GetStatus().state == SERVO_STATE_ADC_FAULT, 1);
  }
  check("eighth healthy batch releases ADC fault in coast state",
        duty == 0 && Servo_Control_GetStatus().state == SERVO_STATE_ADC_FAULT, 1);
  run_with_raw(6013U, 2000U, 0U, true);
  run_with_raw(6014U, 2000U, 0U, true);
  run_with_raw(6015U, 2000U, 0U, true);
  check("three near-zero ADC batches also latch fault and coast",
        duty == 0 && Servo_Control_GetStatus().state == SERVO_STATE_ADC_FAULT, 1);
  now_ms = 7000U; feedback = 2000U; raw_feedback = 2000U;
  Servo_Control_Init();
  run(7000U, 2000U, true);
  run_with_raw_at(7001U, 2000U, 2000U, 6996U, true);
  check("stale ADC sample immediately latches fault and coasts",
        duty == 0 && Servo_Control_GetStatus().state == SERVO_STATE_ADC_FAULT, 1);
#endif
  {
    LcdmRawVelocityGuard guard;
    int16_t selected_velocity = 0;
    bool raw_selected = false;
    LcdmRawVelocityGuard_Reset(&guard);
    check("raw velocity guard seeds from a fresh batch",
          LcdmRawVelocityGuard_Update(&guard, 10U, 10U, 2000U, 0, true,
                                      &selected_velocity, &raw_selected), 1);
    LcdmRawVelocityGuard_Update(&guard, 11U, 11U, 2005U, 0, true,
                                &selected_velocity, &raw_selected);
    check("one raw spike cannot replace filtered velocity",
          raw_selected, false);
    LcdmRawVelocityGuard_Update(&guard, 12U, 12U, 2005U, 0, true,
                                &selected_velocity, &raw_selected);
    LcdmRawVelocityGuard_Update(&guard, 13U, 13U, 2005U, 0, true,
                                &selected_velocity, &raw_selected);
    check("isolated raw spike ages out of the 2-of-3 vote",
          raw_selected, false);

    LcdmRawVelocityGuard_Reset(&guard);
    LcdmRawVelocityGuard_Update(&guard, 20U, 20U, 2000U, 0, true,
                                &selected_velocity, &raw_selected);
    LcdmRawVelocityGuard_Update(&guard, 21U, 21U, 2003U, 0, true,
                                &selected_velocity, &raw_selected);
    check("first raw movement sample waits for a second vote",
          raw_selected, false);
    LcdmRawVelocityGuard_Update(&guard, 22U, 22U, 2006U, 0, true,
                                &selected_velocity, &raw_selected);
    check("persistent raw motion overrides a lagging filter",
          raw_selected && selected_velocity == 48, 1);
    LcdmRawVelocityGuard_Update(&guard, 23U, 23U, 2008U, 64, true,
                                &selected_velocity, &raw_selected);
    check("raw velocity never lowers a faster filtered estimate",
          !raw_selected && selected_velocity == 64, 1);
    LcdmRawVelocityGuard_Update(&guard, 24U, 24U, 2005U, 0, true,
                                &selected_velocity, &raw_selected);
    check("first raw direction reversal waits for vote alignment",
          raw_selected, false);
    LcdmRawVelocityGuard_Update(&guard, 25U, 25U, 2002U, 0, true,
                                &selected_velocity, &raw_selected);
    check("raw velocity vote follows direction through zero crossing",
          raw_selected && selected_velocity == -48, 1);

    LcdmRawVelocityGuard_Reset(&guard);
    LcdmRawVelocityGuard_Update(&guard, 30U, 30U, 2000U, 0, true,
                                &selected_velocity, &raw_selected);
    LcdmRawVelocityGuard_Update(&guard, 31U, 31U, 1997U, 0, true,
                                &selected_velocity, &raw_selected);
    LcdmRawVelocityGuard_Update(&guard, 32U, 32U, 1994U, 0, true,
                                &selected_velocity, &raw_selected);
    check("confirmed reverse raw motion preserves its signed direction",
          raw_selected && selected_velocity == -48, 1);
    check("stale raw sample fails closed to the filtered estimate",
          !LcdmRawVelocityGuard_Update(&guard, 40U, 35U, 1980U, 16, true,
                                      &selected_velocity, &raw_selected) &&
          !raw_selected && selected_velocity == 16 && guard.seeded == 0U, 1);

    LcdmRawVelocityGuard_Reset(&guard);
    LcdmRawVelocityGuard_Update(&guard, 0xFFFFFFFEUL, 0xFFFFFFFEUL,
                                2000U, 0, true, &selected_velocity, &raw_selected);
    LcdmRawVelocityGuard_Update(&guard, 0xFFFFFFFFUL, 0xFFFFFFFFUL,
                                2003U, 0, true, &selected_velocity, &raw_selected);
    LcdmRawVelocityGuard_Update(&guard, 0U, 0U, 2006U, 0, true,
                                &selected_velocity, &raw_selected);
    check("fresh raw velocity vote handles millisecond tick wrap",
          raw_selected && selected_velocity == 48, 1);
  }
  return failures ? 1 : 0;
}
