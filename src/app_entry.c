#include "main.h"
#include "adc_feedback.h"
#include "board.h"
#include "hbridge.h"
#include "pwm_input.h"
#include "servo_adaptive.h"
#include "servo_config.h"
#include "servo_control.h"
#include "servo_model_store.h"
#include "servo_params.h"
#include "tjc_lcdm.h"
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
#include "py32f0xx_hal_uart.h"
#endif
#include "lcdm_format.h"
#include "lcdm_brake_predictor.h"
#include "lcdm_customer_brake.h"
#include "lcdm_r01_jog_control.h"
#include "lcdm_motion_phase.h"
#include "lcdm_output_guard.h"
#include "lcdm_rx_ring.h"
#include "servo_stability_timer.h"
#include "lcdm_trajectory.h"
#include "lcdm_velocity_observer.h"
#include "lcdm_runtime_scheduler.h"
#include <limits.h>
#include <string.h>

#ifndef SERVO_R01_TEST_DISABLE_MICRO_TRACE
#define SERVO_R01_TEST_DISABLE_MICRO_TRACE 0
#endif

#ifndef SERVO_ENABLE_INTERNAL_STEP_TEST
#define SERVO_ENABLE_INTERNAL_STEP_TEST 0
#endif
#ifndef SERVO_ENABLE_PA0_POT_POWER
#define SERVO_ENABLE_PA0_POT_POWER 0
#endif
#ifndef SERVO_ADC_SUBSAMPLE_DIAGNOSTIC
#define SERVO_ADC_SUBSAMPLE_DIAGNOSTIC 0
#endif
#ifndef SERVO_R01_ADC_CAPTURE_ON_OUTPUT
#define SERVO_R01_ADC_CAPTURE_ON_OUTPUT 0
#endif
#ifndef SERVO_R01_TEST_DUTY_INVERT
#define SERVO_R01_TEST_DUTY_INVERT 0
#endif
#ifndef SERVO_R01_EXPLICIT_ARM
#define SERVO_R01_EXPLICIT_ARM 0
#endif
#ifndef SERVO_R01_PRODUCTION_LOOP_TEST
#define SERVO_R01_PRODUCTION_LOOP_TEST 0
#endif
#ifndef SERVO_R01_TOUCH_JOG_TEST
#define SERVO_R01_TOUCH_JOG_TEST 0
#endif
#ifndef SERVO_R01_TOUCH_JOG_MAX_DUTY
#define SERVO_R01_TOUCH_JOG_MAX_DUTY 100
#endif
#ifndef SERVO_R01_TOUCH_JOG_TARGET_STEP_ADC
#define SERVO_R01_TOUCH_JOG_TARGET_STEP_ADC 8
#endif
#ifndef SERVO_R01_TOUCH_JOG_BRAKE_LEAD_ADC
#define SERVO_R01_TOUCH_JOG_BRAKE_LEAD_ADC 3
#endif
#ifndef SERVO_R01_TOUCH_JOG_POSITION_LIMIT_ADC
#define SERVO_R01_TOUCH_JOG_POSITION_LIMIT_ADC 8
#endif
#ifndef SERVO_R01_TOUCH_JOG_MAX_MS
#define SERVO_R01_TOUCH_JOG_MAX_MS 150U
#endif
#ifndef SERVO_R01_TOUCH_JOG_MAX_DRIVE_MS
#define SERVO_R01_TOUCH_JOG_MAX_DRIVE_MS 35U
#endif
#ifndef SERVO_R01_LCD_ONLY_TEST
#define SERVO_R01_LCD_ONLY_TEST 0
#endif
#ifndef SERVO_R01_CENTER_RETURN_TEST
#define SERVO_R01_CENTER_RETURN_TEST 0
#endif
#ifndef SERVO_HBRIDGE_FORCE_COAST
#define SERVO_HBRIDGE_FORCE_COAST 0
#endif
#ifndef SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
#define SERVO_ENABLE_LCDM_MOTION_PHASE_TEST 0
#endif
#ifndef SERVO_LCDM_MOTION_PHASE_TIMEOUT_MS
#define SERVO_LCDM_MOTION_PHASE_TIMEOUT_MS 500U
#endif
#ifndef SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE
#define SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE 200U
#endif
#ifndef SERVO_LCDM_MOTION_PHASE_STEP_US
#define SERVO_LCDM_MOTION_PHASE_STEP_US 50U
#endif
#ifndef SERVO_LCDM_MOTION_PHASE_DIRECTION
#define SERVO_LCDM_MOTION_PHASE_DIRECTION 0
#endif
#ifndef SERVO_LCDM_MOTION_PHASE_BASE_PULSE_US
#define SERVO_LCDM_MOTION_PHASE_BASE_PULSE_US 1500U
#endif
#ifndef SERVO_LCDM_MOTION_PHASE_POSITION_LIMIT_ADC
#define SERVO_LCDM_MOTION_PHASE_POSITION_LIMIT_ADC 8U
#endif
#define SERVO_LCDM_MOTION_PHASE_ARM_MAGIC 0x50484153UL
#ifndef SERVO_PA6_SINGLE_PULSE_TEST
#define SERVO_PA6_SINGLE_PULSE_TEST 0
#endif
#ifndef SERVO_PA6_SINGLE_PULSE_WIDTH_US
#define SERVO_PA6_SINGLE_PULSE_WIDTH_US 100U
#endif

#define LCDM_SERVO_STATE_BAD 3U
#ifndef SERVO_R01_TEST_MAX_DUTY
#define SERVO_R01_TEST_MAX_DUTY 40
#endif
#ifndef SERVO_R01_TEST_STEP_US
#define SERVO_R01_TEST_STEP_US 1
#endif
#ifndef SERVO_R01_TEST_DWELL_MS
#define SERVO_R01_TEST_DWELL_MS 1000U
#endif
#ifndef SERVO_R01_TEST_ANCHOR_PULSE_US
#define SERVO_R01_TEST_ANCHOR_PULSE_US 1500U
#endif
#ifndef SERVO_R01_TEST_TIMEOUT_MS
#define SERVO_R01_TEST_TIMEOUT_MS 1000U
#endif
#ifndef SERVO_R01_TEST_STAIRCASE
#define SERVO_R01_TEST_STAIRCASE 0
#endif
#ifndef SERVO_R01_TEST_STAIRCASE_RANGE_US
#define SERVO_R01_TEST_STAIRCASE_RANGE_US 50U
#endif
#ifndef SERVO_R01_TEST_STAIRCASE_PREHOLD_MS
#define SERVO_R01_TEST_STAIRCASE_PREHOLD_MS 250U
#endif
#ifndef SERVO_R01_TEST_STAIRCASE_DIRECTION
#define SERVO_R01_TEST_STAIRCASE_DIRECTION 0
#endif
#ifndef SERVO_R01_TEST_STAIRCASE_HOLD_MS
#define SERVO_R01_TEST_STAIRCASE_HOLD_MS 0U
#endif
#ifndef SERVO_R01_TEST_DIRECT_HOLD_MS
#define SERVO_R01_TEST_DIRECT_HOLD_MS 300U
#endif
#ifndef SERVO_R01_TEST_DIRECT_PREHOLD_MS
#define SERVO_R01_TEST_DIRECT_PREHOLD_MS 250U
#endif
#ifndef SERVO_R01_TEST_PRELOAD_STEP_US
#define SERVO_R01_TEST_PRELOAD_STEP_US 0
#endif
#ifndef SERVO_R01_TEST_PRELOAD_HOLD_MS
#define SERVO_R01_TEST_PRELOAD_HOLD_MS 0U
#endif
#ifndef SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT
#define SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT 0
#endif
#ifndef SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION
#define SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION 0
#endif
#ifndef SERVO_R01_TEST_MOTION_CONFIRM_ADC
#define SERVO_R01_TEST_MOTION_CONFIRM_ADC 1U
#endif
#ifndef SERVO_R01_TEST_MOTION_CONFIRM_SAMPLES
#define SERVO_R01_TEST_MOTION_CONFIRM_SAMPLES 3U
#endif
#ifndef SERVO_R01_TEST_STOP_BRAKE_MS
#define SERVO_R01_TEST_STOP_BRAKE_MS 0U
#endif
#ifndef SERVO_R01_TEST_COUNTERDRIVE_DUTY
#define SERVO_R01_TEST_COUNTERDRIVE_DUTY 120U
#endif
#ifndef SERVO_R01_TEST_POSITION_LIMIT_ADC
#define SERVO_R01_TEST_POSITION_LIMIT_ADC 32U
#endif
#ifndef SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
#define SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY 0
#endif
#ifndef SERVO_R01_TEST_ENDPOINT_TOLERANCE_ADC
#define SERVO_R01_TEST_ENDPOINT_TOLERANCE_ADC 8U
#endif
#if SERVO_R01_PRODUCTION_LOOP_TEST
extern volatile uint8_t g_r01_prod_motion_locked;
extern volatile uint16_t g_r01_prod_max_displacement_adc;
#endif
/* Keep the diagnostic stop-brake observer separate from product state. */
#if SERVO_R01_TEST_STOP_BRAKE_MS > 0U
#if SERVO_R01_TEST_COUNTERDRIVE_DUTY > SERVO_R01_TEST_MAX_DUTY
#define R01_TEST_STOP_BRAKE_BASE_DUTY SERVO_R01_TEST_MAX_DUTY
#else
#define R01_TEST_STOP_BRAKE_BASE_DUTY SERVO_R01_TEST_COUNTERDRIVE_DUTY
#endif
static uint8_t s_r01_stop_brake_active;
static int8_t s_r01_stop_brake_direction;
static uint32_t s_r01_stop_brake_start_ms;
static uint32_t s_r01_stop_brake_update_ms;
static int32_t s_r01_stop_brake_velocity_q4_per_ms;
static uint32_t s_r01_stop_velocity_last_sample_ms;
static uint16_t s_r01_stop_velocity_previous_adc;
#endif
#if SERVO_R01_TEST_STAIRCASE
extern volatile uint16_t g_r01_prod_anchor_adc;
#endif
#if SERVO_R01_EXPLICIT_ARM && ((!SERVO_ENABLE_INTERNAL_STEP_TEST && !SERVO_R01_EXTERNAL_INPUT_TEST) || (SERVO_HBRIDGE_FORCE_COAST && !SERVO_R01_LCD_ONLY_TEST) || SERVO_R01_TEST_MAX_DUTY > 500)
#error Explicit R01 motion arm requires an active center test capped at 500 permille or lower.
#endif
#if SERVO_R01_EXPLICIT_ARM && SERVO_R01_TEST_STAIRCASE && \
    (SERVO_R01_TEST_STEP_US < 1 || SERVO_R01_TEST_STEP_US > 50)
#error The R01 staircase step must be 1..50 us.
#endif
#if SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION && \
    (!SERVO_R01_TEST_STAIRCASE || !SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT)
#error Stop-on-motion requires an endpoint-hold R01 staircase.
#endif
#if SERVO_R01_TEST_STAIRCASE_DIRECTION != 0 && \
    (!SERVO_R01_EXPLICIT_ARM || !SERVO_R01_TEST_STAIRCASE || \
     !SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT || \
     (SERVO_R01_TEST_STAIRCASE_DIRECTION != 1 && \
      SERVO_R01_TEST_STAIRCASE_DIRECTION != -1))
#error Explicit staircase direction is only valid for armed endpoint-hold diagnostics.
#endif
#if SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION && \
    ((SERVO_R01_TEST_MOTION_CONFIRM_ADC < 1U) || \
     (SERVO_R01_TEST_MOTION_CONFIRM_ADC > 16U))
#error R01 staircase motion-confirm ADC threshold must be 1..16 counts.
#endif
#if SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION && \
    ((SERVO_R01_TEST_MOTION_CONFIRM_SAMPLES < 1U) || \
     (SERVO_R01_TEST_MOTION_CONFIRM_SAMPLES > 3U))
#error R01 staircase motion-confirm sample count must be 1..3.
#endif
#if SERVO_R01_TEST_STOP_BRAKE_MS > 8U
#error R01 stop-on-motion counterdrive must not exceed 8 ms.
#endif
#if (SERVO_R01_TEST_STOP_BRAKE_MS > 0U) && \
    (!SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION || \
     !SERVO_R01_EXPLICIT_ARM || !SERVO_R01_PRODUCTION_LOOP_TEST)
#error R01 stop brake requires the explicitly armed stop-on-motion diagnostic.
#endif
#if SERVO_R01_EXPLICIT_ARM && !SERVO_R01_TEST_STAIRCASE && \
    ((SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && \
      (SERVO_R01_TEST_STEP_US < -8 || SERVO_R01_TEST_STEP_US > 8 || \
       SERVO_R01_TEST_STEP_US == 0)) || \
     (!SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && \
      (SERVO_R01_TEST_STEP_US < 10 || SERVO_R01_TEST_STEP_US > 200 || \
       (SERVO_R01_TEST_STEP_US > 100 && \
        (SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC == 0U || \
         SERVO_R01_TEST_POSITION_LIMIT_ADC > 64U || \
         SERVO_R01_TEST_TIMEOUT_MS > 6000U)))))
#error Direct R01 steps above 100 us require an absolute anchor, <=64 ADC guard and <=6 s cutoff.
#endif
#if SERVO_R01_EXPLICIT_ARM
#define LCDM_SERVO_INTERNAL_TEST_CENTER_US 1500U
#define LCDM_SERVO_R01_STEP_END_MS 50000U
#define LCDM_SERVO_R01_COAST_MS 52000U
#else
#define LCDM_SERVO_INTERNAL_TEST_CENTER_US 1503U
#define LCDM_SERVO_R01_STEP_END_MS 36000U
#define LCDM_SERVO_R01_COAST_MS 38000U
#endif

volatile uint8_t g_servo_model_record_valid;
#if SERVO_PA6_SINGLE_PULSE_TEST
__attribute__((used)) volatile const char g_servo_firmware_version[] = "P50 V10.6SIMB2PA6P";
#endif
#if SERVO_R01_PRODUCTION_LOOP_TEST
#ifndef SERVO_R01_HIGH_RES_TRACE
#define SERVO_R01_HIGH_RES_TRACE 0
#endif
extern volatile uint32_t g_r01_bridge_forward_on_ticks;
extern volatile uint32_t g_r01_bridge_reverse_on_ticks;
#if SERVO_R01_LCD_ONLY_TEST
__attribute__((used)) const char g_servo_firmware_version[] = "P50 V10.6LCDP50";
#else
__attribute__((used)) const char g_servo_firmware_version[] = "P50 V10.6R13LCD";
#endif
volatile uint8_t g_r01_production_test_active;
volatile uint16_t g_r01_production_test_pulse_us = 1500U;
volatile uint8_t g_r01_test_sweep_stage;
volatile uint8_t g_r01_test_sweep_result; /* 0 idle, 1 ramp, 2 return, 3 centered, 4 legacy, 5 timeout, 6 endpoint reached, 7 endpoint miss, 8 motion onset, 9 rail, 10 window coast */
volatile uint16_t g_r01_test_sweep_baseline_adc;
volatile int16_t g_r01_test_sweep_delta_adc;
volatile int16_t g_r01_test_sweep_filtered_delta_adc;
volatile uint16_t g_r01_test_sweep_peak_delta_adc;
volatile uint8_t g_r01_test_sweep_confirm_count;
volatile uint8_t g_r01_test_preload_motion_confirmed;
volatile uint8_t g_r01_test_preload_micro_ready;
__attribute__((used)) volatile int16_t g_r01_test_sweep_limit_trip_filtered_delta_adc;
__attribute__((used)) volatile int16_t g_r01_test_sweep_limit_trip_raw_delta_adc;
__attribute__((used)) volatile uint32_t g_r01_test_sweep_limit_trip_sample_ms;
__attribute__((used)) volatile uint8_t g_r01_test_sweep_limit_trip_valid;
static uint8_t s_r01_test_sweep_return_confirm;
static uint8_t s_r01_test_sweep_limit_confirm;
static uint16_t s_r01_test_sweep_filtered_baseline_adc;
static uint32_t s_r01_test_sweep_motion_last_sample_ms;
static uint32_t s_r01_test_sweep_limit_last_sample_ms;
static uint32_t s_r01_test_sweep_last_feedback_ms;
static uint8_t s_r01_test_sweep_drive_seen;
static uint32_t s_r01_production_test_start_ms;
static uint8_t s_r01_test_preload_complete;
static uint32_t s_r01_test_preload_motion_confirm_ms;
#if SERVO_R01_TEST_STOP_BRAKE_MS > 0U
static void r01_stop_velocity_seed(uint16_t feedback_adc, uint32_t sample_ms)
{
  s_r01_stop_velocity_previous_adc = feedback_adc;
  s_r01_stop_velocity_last_sample_ms = sample_ms;
  s_r01_stop_brake_velocity_q4_per_ms = 0;
}

static void r01_stop_velocity_sample(void)
{
  uint32_t sample_ms = ADC_Feedback_GetRawSampleMs();
  uint32_t dt_ms;
  if (sample_ms == s_r01_stop_velocity_last_sample_ms)
  {
    return;
  }
  dt_ms = sample_ms - s_r01_stop_velocity_last_sample_ms;
  s_r01_stop_velocity_last_sample_ms = sample_ms;
  {
    uint16_t feedback_adc = ADC_Feedback_GetFiltered();
    /* The controller runs on a 1 ms tick. Keep the last estimate if a sample
     * gap appears; this avoids treating stale data as zero speed. */
    if (dt_ms == 1U)
    {
      int32_t measured = ((int32_t)feedback_adc -
                          (int32_t)s_r01_stop_velocity_previous_adc) * 16;
      s_r01_stop_brake_velocity_q4_per_ms = measured;
    }
    s_r01_stop_velocity_previous_adc = feedback_adc;
  }
}

static void r01_stop_brake_apply(void)
{
  uint16_t brake_duty = LcdmCustomerBrake_ScaleDuty(
      R01_TEST_STOP_BRAKE_BASE_DUTY, s_r01_stop_brake_velocity_q4_per_ms,
      s_r01_stop_brake_direction, 96U, 2U);
  HBridge_SetSignedDuty((int16_t)(-
      s_r01_stop_brake_direction * (int32_t)brake_duty));
}
#endif
#if !SERVO_R01_TEST_STAIRCASE && !SERVO_R01_CENTER_RETURN_TEST && !SERVO_R01_TOUCH_JOG_TEST && !SERVO_R01_LCD_ONLY_TEST
__attribute__((used)) volatile int16_t g_r01_prod_requested_step_us;
static int16_t s_r01_production_step_us;
__attribute__((used)) volatile uint8_t g_r01_prod_requested_ramp;
static bool s_r01_production_ramp;
#if !SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && !SERVO_R01_TEST_STAIRCASE
__attribute__((used)) volatile uint8_t g_r01_prod_ramp_seen;
__attribute__((used)) volatile uint16_t g_r01_prod_ramp_target_adc[3];
#endif
#endif
#if SERVO_R01_PRODUCTION_LOOP_TEST && !SERVO_R01_TOUCH_JOG_TEST && !SERVO_R01_LCD_ONLY_TEST
__attribute__((used)) volatile uint8_t g_r01_prod_micro_trace_count;
#if SERVO_R01_TEST_STAIRCASE && SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS > 0U && \
    SERVO_R01_TEST_STAIRCASE_RANGE_US <= 3U
/* A three-step sensitivity run needs only a short trace around each step;
 * keep the full 46-row history for all other diagnostics. */
#define R01_PROD_MICRO_TRACE_SAMPLES 16U
#elif SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
/* Direct sensitivity tests need the onset window, not a full 46-ms trace.
 * Keep 32 one-ms samples while leaving more static RAM for the controller. */
#define R01_PROD_MICRO_TRACE_SAMPLES 32U
#else
#define R01_PROD_MICRO_TRACE_SAMPLES 46U
#endif
#if SERVO_R01_TEST_STAIRCASE
#if SERVO_R01_HIGH_RES_TRACE
#define R01_PROD_MICRO_TRACE_INTERVAL_MS 1U
#if (SERVO_R01_TEST_STAIRCASE_RANGE_US / SERVO_R01_TEST_STEP_US) > 2U
#define R01_PROD_MICRO_TRACE_START_OFFSET_MS \
    (SERVO_R01_TEST_STAIRCASE_PREHOLD_MS + SERVO_R01_TEST_PRELOAD_HOLD_MS + \
     (((SERVO_R01_TEST_STAIRCASE_RANGE_US / SERVO_R01_TEST_STEP_US) - 2U) * \
      SERVO_R01_TEST_DWELL_MS))
#else
#define R01_PROD_MICRO_TRACE_START_OFFSET_MS \
    (SERVO_R01_TEST_STAIRCASE_PREHOLD_MS + SERVO_R01_TEST_PRELOAD_HOLD_MS)
#endif
#elif SERVO_R01_TEST_STAIRCASE_RANGE_US <= 10U && SERVO_R01_TEST_POSITION_LIMIT_ADC <= 50U
#define R01_PROD_MICRO_TRACE_INTERVAL_MS 1U
#define R01_PROD_MICRO_TRACE_START_OFFSET_MS SERVO_R01_TEST_STAIRCASE_PREHOLD_MS
#else
#define R01_PROD_MICRO_TRACE_INTERVAL_MS 20U
#define R01_PROD_MICRO_TRACE_START_OFFSET_MS 0U
#endif
#elif SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
/* A direct microstep is shorter than the old 100-ms cadence. Reuse the
 * existing 46-row buffer at 1 ms; when a same-direction preload is enabled,
 * start exactly at the transition from preload to measured microstep. */
#define R01_PROD_MICRO_TRACE_INTERVAL_MS 1U
#if SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U
#define R01_PROD_MICRO_TRACE_START_OFFSET_MS SERVO_R01_TEST_PRELOAD_HOLD_MS
#else
#define R01_PROD_MICRO_TRACE_START_OFFSET_MS 35U
#endif
#elif SERVO_R01_HIGH_RES_TRACE
#define R01_PROD_MICRO_TRACE_INTERVAL_MS 1U
#define R01_PROD_MICRO_TRACE_START_OFFSET_MS \
    (SERVO_R01_TEST_PRELOAD_HOLD_MS + 35U)
#else
#define R01_PROD_MICRO_TRACE_INTERVAL_MS 100U
#define R01_PROD_MICRO_TRACE_START_OFFSET_MS 0U
#endif
#if SERVO_R01_TEST_STOP_BRAKE_MS > 0U
#undef R01_PROD_MICRO_TRACE_INTERVAL_MS
#define R01_PROD_MICRO_TRACE_INTERVAL_MS 1U
#endif
#define R01_PROD_MICRO_TRACE_FIELDS 5U
__attribute__((used)) volatile uint16_t
    g_r01_prod_micro_trace[R01_PROD_MICRO_TRACE_SAMPLES]
                         [R01_PROD_MICRO_TRACE_FIELDS];
static uint32_t s_r01_prod_micro_trace_last_ms;
#endif
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC
__attribute__((used)) volatile uint8_t g_r01_adc_pause_lcd_refresh;
#endif
#if SERVO_R01_TOUCH_JOG_TEST
#define R01_TOUCH_JOG_TRACE_SAMPLES 46U
#ifndef SERVO_R01_TOUCH_JOG_BRAKE_DUTY
#define SERVO_R01_TOUCH_JOG_BRAKE_DUTY 120U
#endif
#ifndef SERVO_R01_TOUCH_JOG_MAX_BRAKE_MS
#define SERVO_R01_TOUCH_JOG_MAX_BRAKE_MS 15U
#endif
#ifndef SERVO_R01_TOUCH_JOG_MIN_BRAKE_DUTY
#define SERVO_R01_TOUCH_JOG_MIN_BRAKE_DUTY 100U
#endif
static int8_t s_r01_touch_jog_direction;
static uint32_t s_r01_touch_jog_start_ms;
static uint16_t s_r01_touch_jog_anchor_adc;
static uint16_t s_r01_touch_jog_live_adc;
__attribute__((used)) volatile uint16_t g_r01_touch_jog_feedback_adc;
__attribute__((used)) volatile uint16_t g_r01_touch_jog_target_adc;
__attribute__((used)) volatile uint8_t g_r01_touch_jog_trace_count;
__attribute__((used)) volatile uint8_t g_r01_touch_jog_trace[R01_TOUCH_JOG_TRACE_SAMPLES][12];
__attribute__((used)) volatile uint32_t g_r01_touch_jog_trace_start_ms;
static uint32_t s_r01_touch_jog_trace_last_ms;
static uint8_t s_r01_touch_jog_trace_active;
static LcdmR01JogState s_r01_touch_jog_control;
static const LcdmR01JogConfig s_r01_touch_jog_config = {
  SERVO_R01_TOUCH_JOG_TARGET_STEP_ADC, SERVO_R01_TOUCH_JOG_BRAKE_LEAD_ADC,
  SERVO_R01_TOUCH_JOG_POSITION_LIMIT_ADC,
  SERVO_R01_TOUCH_JOG_MAX_DUTY, SERVO_R01_TOUCH_JOG_BRAKE_DUTY, 80U, 1U,
  SERVO_R01_TOUCH_JOG_MIN_BRAKE_DUTY,
  SERVO_R01_TOUCH_JOG_MAX_MS, SERVO_R01_TOUCH_JOG_MAX_DRIVE_MS,
  SERVO_R01_TOUCH_JOG_MAX_BRAKE_MS, 3U
};
static uint32_t s_r01_touch_jog_update_ms;

static void r01_touch_jog_trace_begin(uint32_t now_ms)
{
  g_r01_touch_jog_trace_count = 0U;
  g_r01_touch_jog_trace_start_ms = now_ms;
  s_r01_touch_jog_trace_last_ms = now_ms - 4U;
  s_r01_touch_jog_trace_active = 1U;
}

static void r01_touch_jog_trace_sample(uint32_t now_ms)
{
  uint32_t elapsed_ms;
  uint32_t vdd_age_ms;
  uint8_t index;
  uint16_t raw_adc;
  uint16_t feedback_adc;
  uint16_t vdd_mv;
  int16_t trace_duty;
  int32_t trace_velocity;
  if (s_r01_touch_jog_trace_active == 0U)
  {
    return;
  }
  elapsed_ms = (uint32_t)(now_ms - g_r01_touch_jog_trace_start_ms);
  if ((elapsed_ms >= 184U) ||
      (g_r01_touch_jog_trace_count >= R01_TOUCH_JOG_TRACE_SAMPLES))
  {
    s_r01_touch_jog_trace_active = 0U;
    return;
  }
  index = g_r01_touch_jog_trace_count;
  /* Keep the compact trace through a longer coast/settle tail. The 4ms
   * interval preserves phase trends while allowing 180ms of observation in
   * the existing fixed RAM budget. */
  if ((elapsed_ms - (uint32_t)(s_r01_touch_jog_trace_last_ms - g_r01_touch_jog_trace_start_ms)) < 4U)
  {
    return;
  }
  raw_adc = (g_r01_production_test_active != 0U) ? s_r01_touch_jog_live_adc :
                                                    ADC_Feedback_ReadRaw();
  /* The controller feedback freezes when the bounded jog goes inactive.
   * Keep the trace's feedback column live during the coast/settle tail so a
   * post-stop position is never mistaken for the last in-control sample. */
  feedback_adc = (g_r01_production_test_active != 0U) ?
      s_r01_touch_jog_control.previous_adc : raw_adc;
  if (g_r01_production_test_active == 0U)
  {
    g_r01_touch_jog_feedback_adc = raw_adc;
  }
  vdd_mv = ADC_Feedback_RefreshVdd();
  {
    uint32_t vdd_sample_ms = ADC_Feedback_GetVddSampleMs();
    int32_t sample_age = (int32_t)(now_ms - vdd_sample_ms);
    vdd_age_ms = (sample_age > 0) ? (uint32_t)sample_age : 0U;
  }
  trace_duty = s_r01_touch_jog_control.last_duty_permille / 4;
  if (trace_duty > 127) trace_duty = 127;
  if (trace_duty < -128) trace_duty = -128;
  trace_velocity = s_r01_touch_jog_control.velocity_q4_per_ms / 4;
  if (trace_velocity > 127) trace_velocity = 127;
  if (trace_velocity < -128) trace_velocity = -128;
  g_r01_touch_jog_trace[index][0] = (uint8_t)elapsed_ms;
  g_r01_touch_jog_trace[index][1] = (uint8_t)(elapsed_ms >> 8);
  g_r01_touch_jog_trace[index][2] = (uint8_t)raw_adc;
  g_r01_touch_jog_trace[index][3] = (uint8_t)(raw_adc >> 8);
  g_r01_touch_jog_trace[index][4] = (uint8_t)feedback_adc;
  g_r01_touch_jog_trace[index][5] = (uint8_t)(feedback_adc >> 8);
  g_r01_touch_jog_trace[index][6] = (uint8_t)vdd_mv;
  g_r01_touch_jog_trace[index][7] = (uint8_t)(vdd_mv >> 8);
  g_r01_touch_jog_trace[index][8] = (uint8_t)((vdd_age_ms > 255U) ? 255U : vdd_age_ms);
  g_r01_touch_jog_trace[index][9] = (uint8_t)((uint8_t)s_r01_touch_jog_control.phase |
      (uint8_t)(s_r01_touch_jog_control.brake_reason << 3));
  g_r01_touch_jog_trace[index][10] = (uint8_t)(int8_t)trace_duty;
  g_r01_touch_jog_trace[index][11] = (uint8_t)(int8_t)trace_velocity;
  g_r01_touch_jog_trace_count = (uint8_t)(index + 1U);
  s_r01_touch_jog_trace_last_ms = now_ms;
}
#endif
#if SERVO_R01_CENTER_RETURN_TEST
volatile uint16_t g_r01_center_live_adc;
volatile uint16_t g_r01_center_start_adc;
volatile uint16_t g_r01_center_target_adc;
volatile uint8_t g_r01_center_result; /* 0 wait, 1 running, 2 centered, 3 no move, 4 wrong way, 5 timeout, 6 start rejected */
#endif
#elif defined(SERVO_PRODUCTION_LCDM) && (SERVO_PRODUCTION_LCDM != 0)
__attribute__((used)) const char g_servo_firmware_version[] = "P50 V10.6";
#endif
#if SERVO_ENABLE_INTERNAL_STEP_TEST
#if SERVO_R01_EXPLICIT_ARM && !SERVO_HBRIDGE_FORCE_COAST
volatile uint32_t g_r01_active_test_arm_request;
#endif
volatile uint32_t g_r01_diag_nonzero_request_count;
volatile uint16_t g_r01_diag_max_abs_request_duty;
volatile int16_t g_r01_diag_last_request_duty;
volatile uint16_t g_r01_diag_min_feedback_when_request = 0xFFFFU;
volatile uint16_t g_r01_diag_max_feedback_when_request;
volatile uint16_t g_r01_diag_min_vdd_when_request = 0xFFFFU;
volatile uint16_t g_r01_diag_max_vdd_when_request;
/* Latched guard reason: 1=position excursion, 2=opposite feedback trend. */
volatile uint8_t g_r01_diag_lock_reason;
volatile uint16_t g_r01_diag_control_adc;
volatile uint16_t g_r01_diag_lock_feedback;
volatile int16_t g_r01_diag_lock_error;
volatile int16_t g_r01_diag_lock_displacement;
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC
extern volatile uint32_t g_adc_diag_snapshot_request;
extern volatile uint32_t g_adc_diag_snapshot_ack;
#endif
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC && SERVO_ENABLE_INTERNAL_STEP_TEST && \
    !SERVO_R01_PRODUCTION_LOOP_TEST
/* Per-command aggregate: count, raw min/max, feedback min/max, VDD min/max, peak |duty|. */
volatile uint16_t g_r01_stage_stats[4][8] = {
  {0U, 0xFFFFU, 0U, 0xFFFFU, 0U, 0xFFFFU, 0U, 0U},
  {0U, 0xFFFFU, 0U, 0xFFFFU, 0U, 0xFFFFU, 0U, 0U},
  {0U, 0xFFFFU, 0U, 0xFFFFU, 0U, 0xFFFFU, 0U, 0U},
  {0U, 0xFFFFU, 0U, 0xFFFFU, 0U, 0xFFFFU, 0U, 0U}
};
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC && SERVO_ENABLE_INTERNAL_STEP_TEST && \
    !SERVO_R01_PRODUCTION_LOOP_TEST
static uint8_t s_adc_diag_sweep_started;
static void lcdm_r01_stage_record(uint16_t pulse_us, uint16_t raw_adc,
                                  uint16_t feedback_adc, int16_t applied_duty)
{
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC
  if (s_adc_diag_sweep_started != 0U && (pulse_us >= 1503U) && (pulse_us <= 1506U))
  {
    volatile uint16_t *stats = g_r01_stage_stats[pulse_us - 1503U];
    uint16_t vdd = ADC_Feedback_GetVddMv();
    if ((stats[0] & 0x3FFFU) != 0x3FFFU) stats[0]++;
    if (applied_duty > 0) stats[0] |= 0x4000U;
    if (applied_duty < 0) stats[0] |= 0x8000U;
    if (raw_adc < stats[1]) stats[1] = raw_adc;
    if (raw_adc > stats[2]) stats[2] = raw_adc;
    if (feedback_adc < stats[3]) stats[3] = feedback_adc;
    if (feedback_adc > stats[4]) stats[4] = feedback_adc;
    if ((vdd != 0U) && (vdd < stats[5])) stats[5] = vdd;
    if (vdd > stats[6]) stats[6] = vdd;
    uint16_t abs_duty = (applied_duty < 0) ?
      (uint16_t)(-applied_duty) : (uint16_t)applied_duty;
    if (abs_duty > stats[7]) stats[7] = abs_duty;
  }
#else
  (void)pulse_us; (void)raw_adc; (void)feedback_adc; (void)applied_duty;
#endif
}
#endif
#endif
#if SERVO_ENABLE_INTERNAL_STEP_TEST && SERVO_ADC_SUBSAMPLE_DIAGNOSTIC
/* The SWD monitor arms the one-shot center sweep after capture has started. */
volatile uint32_t g_adc_diag_start_request;
#endif
#endif /* SERVO_ENABLE_INTERNAL_STEP_TEST globals */

#ifndef SERVO_ENABLE_HBRIDGE_IO_TEST
#define SERVO_ENABLE_HBRIDGE_IO_TEST 0
#endif

#ifndef SERVO_ENABLE_ADC_LED_TEST
#define SERVO_ENABLE_ADC_LED_TEST 0
#endif

#ifndef SERVO_ENABLE_PA7_SQUARE_TEST
#define SERVO_ENABLE_PA7_SQUARE_TEST 0
#endif

#ifndef SERVO_ENABLE_PA7_TJC_TEST
#define SERVO_ENABLE_PA7_TJC_TEST 0
#endif

#ifndef SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
#define SERVO_ENABLE_LCDM_RUNTIME_UI_TEST 0
#endif
#ifndef SERVO_R04_UI_REDRAW_STRESS
#define SERVO_R04_UI_REDRAW_STRESS 0
#endif
#ifndef SERVO_R04_TIMING_TRACE
#define SERVO_R04_TIMING_TRACE 0
#endif

#ifndef SERVO_TJC_SOFT_TX
#define SERVO_TJC_SOFT_TX 0
#endif

static void app_model_store_init_context(void);
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
static int16_t lcdm_servo_loop_update_fast(void);
static void lcdm_runtime_service_motor_control(uint8_t context);
#endif

static void app_use_flash_vector_table(void)
{
  SCB->VTOR = FLASH_BASE;
  __DSB();
  __ISB();
  __enable_irq();
}

void _init(void)
{
}

void _fini(void)
{
}

#if SERVO_ENABLE_PA7_SQUARE_TEST || SERVO_ENABLE_PA7_TJC_TEST || SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
static void wait_systick_ticks(uint32_t ticks)
{
  uint32_t elapsed = 0U;
  uint32_t reload = SysTick->LOAD + 1U;
  uint32_t previous = SysTick->VAL;

  while (elapsed < ticks)
  {
    uint32_t current = SysTick->VAL;
    if (previous >= current)
    {
      elapsed += previous - current;
    }
    else
    {
      elapsed += previous + (reload - current);
    }
    previous = current;
  }
}
#endif

#if SERVO_ENABLE_PA7_SQUARE_TEST
static void run_pa7_square_test(void)
{
  GPIO_InitTypeDef gpio = {0};
  uint32_t half_cycles = 0U;
  uint32_t half_period_ticks;
  bool state = false;

  Board_Init();

  __HAL_RCC_GPIOA_CLK_ENABLE();
  gpio.Pin = GPIO_PIN_7;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_PULLDOWN;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &gpio);
  GPIOA->BRR = GPIO_PIN_7;

  half_period_ticks = SystemCoreClock / 2000U;
  __disable_irq();
  while (1)
  {
    wait_systick_ticks(half_period_ticks);
    if (state)
    {
      GPIOA->BRR = GPIO_PIN_7;
      state = false;
    }
    else
    {
      GPIOA->BSRR = GPIO_PIN_7;
      state = true;
    }

    half_cycles++;
    if ((half_cycles % 1000U) < 80U)
    {
      GPIOA->BRR = GPIO_PIN_5;
    }
    else
    {
      GPIOA->BSRR = GPIO_PIN_5;
    }
  }
}
#endif

static void app_model_store_init_context(void)
{
  const ServoParams *params = Servo_Params_Get();
  uint32_t fingerprint = Servo_Params_Crc32(params);

  /* VREFINT reports MCU VDD, not a verified motor-rail voltage. Fail closed
   * until the board wiring identifies a trustworthy motor-supply measurement. */
  Servo_ModelStore_InitFor(params->model_id, params->profile_id, fingerprint, 0U, 100U);
}

#if SERVO_ENABLE_PA7_TJC_TEST || SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
static volatile uint32_t s_pa7_tjc_rx_byte_count;
static volatile uint32_t s_pa7_tjc_rx_frame_error_count;
static volatile uint8_t s_pa7_tjc_last_rx_byte;
static uint32_t s_pa7_tjc_baud = 9600U;
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
enum
{
  R04_SERVICE_CONTEXT_WAIT = 0U,
  R04_SERVICE_CONTEXT_UART = 1U,
  R04_SERVICE_CONTEXT_TOUCH = 2U,
  R04_SERVICE_CONTEXT_MAIN = 3U
};
static UART_HandleTypeDef s_lcdm_runtime_uart;
static bool s_lcdm_runtime_uart_ready;
static bool s_lcdm_runtime_control_ready;
static uint32_t s_lcdm_runtime_last_motor_ms;
/* Scheduler-side fault handling needs these runtime state objects before the
 * LCDM control implementation appears later in this translation unit. */
static int16_t s_lcdm_servo_current_duty;
static int16_t s_lcdm_servo_current_velocity;
static int16_t s_lcdm_servo_ref_velocity;
static uint8_t s_lcdm_servo_current_state;
static uint8_t s_lcdm_servo_ab_seeded;
static int32_t s_lcdm_servo_traj_vel_q4;
static int8_t s_lcdm_servo_output_dir;
static uint32_t s_lcdm_servo_reverse_dead_until_ms;
static uint8_t s_lcdm_servo_reverse_dead_active;
static uint8_t s_lcdm_servo_customer_active;
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
static LcdmMotionPhase s_lcdm_motion_phase = LCDM_MOTION_PHASE_COAST;
static uint8_t s_lcdm_motion_phase_armed;
static uint16_t s_lcdm_motion_phase_start_adc;
static uint8_t s_lcdm_motion_phase_position_guard_latched;
static bool s_lcdm_motion_phase_guard_waiting;
static bool s_lcdm_motion_phase_soft_brake;
static bool s_lcdm_motion_phase_corrected;
__attribute__((used)) volatile uint16_t g_lcdm_motion_phase_target_adc;
__attribute__((used)) volatile uint8_t g_lcdm_motion_phase_stop_flags;
static uint16_t s_lcdm_motion_phase_guard_quiet_adc;
static uint32_t s_lcdm_motion_phase_guard_quiet_ms;
static uint32_t s_lcdm_motion_phase_guard_coast_ms;
static uint16_t s_lcdm_motion_phase_peak_velocity_q4;
static uint32_t s_lcdm_motion_phase_brake_hold_until_ms;
static int8_t s_lcdm_motion_phase_brake_dir;
static int16_t s_lcdm_motion_phase_target_offset_adc = 32767;
__attribute__((used)) volatile uint32_t g_lcdm_motion_phase_arm_request;
__attribute__((used)) volatile uint8_t g_lcdm_motion_phase_use_internal_pwm;
__attribute__((used)) volatile uint8_t g_lcdm_motion_phase_trace_count;
__attribute__((used)) volatile uint8_t g_lcdm_motion_phase_trace[24][12];
__attribute__((used)) volatile uint32_t g_lcdm_motion_phase_trace_start_ms;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_requested_duty;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_final_duty;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_error_adc;
__attribute__((used)) volatile uint8_t g_lcdm_motion_phase_feedback_valid;
__attribute__((used)) volatile uint16_t g_lcdm_motion_phase_active_loops;
__attribute__((used)) volatile uint8_t g_lcdm_motion_phase_seen_mask;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_request_min;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_request_max;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_final_min;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_final_max;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_error_min;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_error_max;
__attribute__((used)) volatile uint16_t g_lcdm_motion_phase_feedback_min;
__attribute__((used)) volatile uint16_t g_lcdm_motion_phase_feedback_max;
__attribute__((used)) volatile uint16_t g_lcdm_motion_phase_valid_loops;
__attribute__((used)) volatile uint8_t g_lcdm_motion_phase_exit_reason;
__attribute__((used)) volatile uint8_t g_lcdm_motion_phase_exit_phase;
__attribute__((used)) volatile uint8_t g_lcdm_motion_phase_exit_state;
__attribute__((used)) volatile uint16_t g_lcdm_motion_phase_exit_elapsed_ms;
__attribute__((used)) volatile uint16_t g_lcdm_motion_phase_exit_feedback_adc;
__attribute__((used)) volatile int16_t g_lcdm_motion_phase_exit_hbridge_duty;
__attribute__((used)) volatile uint16_t g_lcdm_motion_phase_exit_count;

static uint32_t s_lcdm_motion_phase_trace_last_ms;
static uint8_t s_lcdm_motion_phase_trace_active;

static void lcdm_motion_phase_trace_begin(uint32_t now_ms)
{
  g_lcdm_motion_phase_trace_count = 0U;
  g_lcdm_motion_phase_trace_start_ms = now_ms;
  s_lcdm_motion_phase_trace_last_ms = now_ms - 1U;
  s_lcdm_motion_phase_trace_active = 1U;
}

static void lcdm_motion_phase_trace_sample(uint32_t now_ms,
                                           uint16_t raw_adc,
                                           uint16_t feedback_adc,
                                           int32_t velocity_q4,
                                           int16_t requested_duty,
                                           int16_t final_duty,
                                           LcdmMotionPhase phase)
{
  uint32_t elapsed_ms;
  uint8_t index;
  volatile uint8_t *sample;
  uint32_t interval_ms;
  int16_t velocity_sample;

  if (s_lcdm_motion_phase_trace_active == 0U)
  {
    return;
  }
  elapsed_ms = now_ms - g_lcdm_motion_phase_trace_start_ms;
  if ((elapsed_ms > 800U) || (g_lcdm_motion_phase_trace_count >= 24U))
  {
    s_lcdm_motion_phase_trace_active = 0U;
    return;
  }
  index = g_lcdm_motion_phase_trace_count;
  /* Keep the first three one-millisecond samples, then span an 800-ms
   * guarded motion with the fixed 24-entry buffer. */
  interval_ms = (index < 3U) ? 1U : 38U;
  if ((now_ms - s_lcdm_motion_phase_trace_last_ms) < interval_ms)
  {
    return;
  }
  sample = &g_lcdm_motion_phase_trace[index][0];
  velocity_sample = (velocity_q4 > INT16_MAX) ? INT16_MAX :
                    ((velocity_q4 < INT16_MIN) ? INT16_MIN : (int16_t)velocity_q4);
  sample[0] = (uint8_t)elapsed_ms;
  sample[1] = (uint8_t)raw_adc;
  sample[2] = (uint8_t)(raw_adc >> 8);
  sample[3] = (uint8_t)feedback_adc;
  sample[4] = (uint8_t)(feedback_adc >> 8);
  sample[5] = (uint8_t)velocity_sample;
  sample[6] = (uint8_t)((uint16_t)velocity_sample >> 8);
  sample[7] = (uint8_t)requested_duty;
  sample[8] = (uint8_t)((uint16_t)requested_duty >> 8);
  sample[9] = (uint8_t)final_duty;
  sample[10] = (uint8_t)((uint16_t)final_duty >> 8);
  sample[11] = (uint8_t)(((uint8_t)phase & 0x3FU) |
                         (uint8_t)(((elapsed_ms >> 8) & 0x03U) << 6));
  g_lcdm_motion_phase_trace_count = (uint8_t)(index + 1U);
  s_lcdm_motion_phase_trace_last_ms = now_ms;
}
#endif
static int8_t s_lcdm_servo_customer_dir;
static void __attribute__((noinline)) lcdm_servo_customer_profile_clear(uint8_t reason);
static LcdmVelocityObserver s_lcdm_velocity_observer;
volatile uint16_t g_r04_scheduler_overrun_context_nibbles;
volatile uint32_t g_r04_scheduler_dropped_tick_count;
volatile uint16_t g_r04_scheduler_max_dropped_ticks;
#if SERVO_R04_TIMING_TRACE
volatile uint32_t g_r04_timing_samples;
volatile uint16_t g_r04_timing_bin_0_lt500;
volatile uint16_t g_r04_timing_bin_1_500_899;
volatile uint16_t g_r04_timing_bin_2_900_1100;
volatile uint16_t g_r04_timing_bin_3_1101_1500;
volatile uint16_t g_r04_timing_bin_4_1501_2000;
volatile uint16_t g_r04_timing_bin_5_2001_4000;
volatile uint16_t g_r04_timing_bin_6_4001_10000;
volatile uint16_t g_r04_timing_bin_7_gt10000;
volatile uint32_t g_r04_timing_max_interval_us;
volatile uint32_t g_r04_timing_max_exec_us;
volatile uint32_t g_r04_timing_exec_over_1000us;
static uint32_t s_r04_timing_last_start_us;
#if SERVO_ENABLE_INTERNAL_STEP_TEST
volatile uint32_t g_r04_sweep_start_request;
static uint8_t s_r04_sweep_started;
#endif

static uint32_t lcdm_r04_time_us(void)
{
  uint32_t ms0 = HAL_GetTick();
  uint32_t val = SysTick->VAL;
  uint32_t ms1 = HAL_GetTick();
  uint32_t reload = SysTick->LOAD + 1U;
  if (ms0 != ms1)
  {
    val = SysTick->VAL;
    ms0 = ms1;
  }
  uint32_t phase_us = (reload != 0U) ? (((reload - val) * 1000U) / reload) : 0U;
  return ms0 * 1000U + phase_us;
}

static void lcdm_r04_record_interval(uint32_t interval_us)
{
  uint8_t bin = (interval_us < 500U) ? 0U :
                (interval_us < 900U) ? 1U :
                (interval_us <= 1100U) ? 2U :
                (interval_us <= 1500U) ? 3U :
                (interval_us <= 2000U) ? 4U :
                (interval_us <= 4000U) ? 5U :
                (interval_us <= 10000U) ? 6U : 7U;
  volatile uint16_t *bins[8] = { &g_r04_timing_bin_0_lt500, &g_r04_timing_bin_1_500_899,
    &g_r04_timing_bin_2_900_1100, &g_r04_timing_bin_3_1101_1500,
    &g_r04_timing_bin_4_1501_2000, &g_r04_timing_bin_5_2001_4000,
    &g_r04_timing_bin_6_4001_10000, &g_r04_timing_bin_7_gt10000 };
  if (*bins[bin] != 0xFFFFU) (*bins[bin])++;
  if (interval_us > g_r04_timing_max_interval_us)
  {
    g_r04_timing_max_interval_us = interval_us;
  }
  g_r04_timing_samples++;
}

static void lcdm_r04_reset_window(void)
{
  g_r04_timing_samples = 0U;
  g_r04_timing_bin_0_lt500 = 0U;
  g_r04_timing_bin_1_500_899 = 0U;
  g_r04_timing_bin_2_900_1100 = 0U;
  g_r04_timing_bin_3_1101_1500 = 0U;
  g_r04_timing_bin_4_1501_2000 = 0U;
  g_r04_timing_bin_5_2001_4000 = 0U;
  g_r04_timing_bin_6_4001_10000 = 0U;
  g_r04_timing_bin_7_gt10000 = 0U;
  g_r04_timing_max_interval_us = 0U;
  g_r04_timing_max_exec_us = 0U;
  g_r04_timing_exec_over_1000us = 0U;
  g_r04_scheduler_overrun_context_nibbles = 0U;
  g_r04_scheduler_dropped_tick_count = 0U;
  g_r04_scheduler_max_dropped_ticks = 0U;
  s_r04_timing_last_start_us = 0U;
}
#endif
#if SERVO_TJC_RX_ENABLE
static volatile uint8_t s_lcdm_rx_ring[LCDM_RX_RING_SIZE];
static volatile uint8_t s_lcdm_rx_head;
static volatile uint8_t s_lcdm_rx_tail;
static volatile uint16_t s_lcdm_rx_overflow_count;
static uint8_t s_lcdm_touch_frame[9];
static uint8_t s_lcdm_touch_index;
#endif
#endif

#ifndef LCDM_TJC_BAUD
#define LCDM_TJC_BAUD           9600U
#endif
#ifndef LCDM_TJC_RECOVERY_BAUD
#define LCDM_TJC_RECOVERY_BAUD  38400U
#endif
#ifndef LCDM_TJC_RECOVERY_BAUD2
#define LCDM_TJC_RECOVERY_BAUD2 115200U
#endif
#ifndef LCDM_TJC_CMD_GAP_MS
#define LCDM_TJC_CMD_GAP_MS     2U
#endif
#ifndef LCDM_TJC_TX_TIMEOUT_MS
#define LCDM_TJC_TX_TIMEOUT_MS  250U
#endif
#ifndef LCDM_TJC_PAGE_CLEAR_MS
#define LCDM_TJC_PAGE_CLEAR_MS  30U
#endif
#ifndef LCDM_TJC_FONT_ID
#define LCDM_TJC_FONT_ID        0U
#endif

static uint32_t app_irq_save(void)
{
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  return primask;
}

static void app_irq_restore(uint32_t primask)
{
  __set_PRIMASK(primask);
}

#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
static void lcdm_runtime_service_motor_control(uint8_t context)
{
  uint32_t now_ms;
  uint32_t elapsed_ms;
  uint32_t dropped_ticks;

  if (!s_lcdm_runtime_control_ready)
  {
    return;
  }

  now_ms = HAL_GetTick();
  elapsed_ms = LcdmRuntimeScheduler_ConsumeElapsed(
      &s_lcdm_runtime_last_motor_ms, now_ms);
  if (elapsed_ms == 0U)
  {
    return;
  }

  dropped_ticks = (elapsed_ms > 1U) ? elapsed_ms - 1U : 0U;
  if (dropped_ticks != 0U)
  {
    uint32_t shift = (uint32_t)(context & 0x03U) * 4U;
    uint16_t count = (uint16_t)((g_r04_scheduler_overrun_context_nibbles >> shift) & 0x0FU);
    if (count < 0x0FU)
    {
      g_r04_scheduler_overrun_context_nibbles =
          (uint16_t)(g_r04_scheduler_overrun_context_nibbles + (1U << shift));
    }
    g_r04_scheduler_dropped_tick_count += dropped_ticks;
    if (dropped_ticks > g_r04_scheduler_max_dropped_ticks)
    {
      g_r04_scheduler_max_dropped_ticks = (dropped_ticks > 0xFFFFU) ?
                                            0xFFFFU : (uint16_t)dropped_ticks;
    }
  }

  if (elapsed_ms > 4U)
  {
    /* A long gap cannot be reconstructed safely; discard stale control state. */
    HBridge_Coast();
    Servo_Adaptive_Update(now_ms, 0, 0, false);
    s_lcdm_servo_current_duty = 0;
    s_lcdm_servo_current_velocity = 0;
    s_lcdm_servo_ref_velocity = 0;
    s_lcdm_servo_current_state = LCDM_SERVO_STATE_BAD;
    s_lcdm_servo_ab_seeded = 0U;
    s_lcdm_velocity_observer.tick_ms = 0U;
    s_lcdm_servo_traj_vel_q4 = 0;
    s_lcdm_servo_output_dir = 0;
    s_lcdm_servo_reverse_dead_active = 0U;
    s_lcdm_servo_reverse_dead_until_ms = 0U;
    lcdm_servo_customer_profile_clear(5U); /* scheduler overrun */
    return;
  }

  /* The fast loop reads HAL_GetTick itself. Run it once with the real elapsed
   * time; replaying several stale slots here would execute multiple updates
   * at the same tick and could write a burst of motor commands. */
#if SERVO_R04_TIMING_TRACE
  uint32_t loop_start_us = lcdm_r04_time_us();
  if (s_r04_timing_last_start_us != 0U)
  {
    lcdm_r04_record_interval(loop_start_us - s_r04_timing_last_start_us);
  }
  s_r04_timing_last_start_us = loop_start_us;
#endif
  (void)lcdm_servo_loop_update_fast();
#if SERVO_R04_TIMING_TRACE
  uint32_t loop_exec_us = lcdm_r04_time_us() - loop_start_us;
  if (loop_exec_us > g_r04_timing_max_exec_us)
  {
    g_r04_timing_max_exec_us = loop_exec_us;
  }
  if (loop_exec_us > 1000U)
  {
    g_r04_timing_exec_over_1000us++;
  }
#endif
}

static void lcdm_runtime_wait_ms_with_control(uint32_t ms)
{
  uint32_t start_ms = HAL_GetTick();

  while ((uint32_t)(HAL_GetTick() - start_ms) < ms)
  {
    lcdm_runtime_service_motor_control(R04_SERVICE_CONTEXT_WAIT);
    if ((uint32_t)(HAL_GetTick() - start_ms) < ms)
    {
      __WFI();
    }
  }
  lcdm_runtime_service_motor_control(R04_SERVICE_CONTEXT_WAIT);
}

#if SERVO_TJC_RX_ENABLE
static void lcdm_rx_ring_reset(void)
{
  uint32_t primask = app_irq_save();
  s_lcdm_rx_head = 0U;
  s_lcdm_rx_tail = 0U;
  s_lcdm_touch_index = 0U;
  app_irq_restore(primask);
}

static void lcdm_rx_ring_push(uint8_t byte)
{
  (void)LcdmRxRing_Push(s_lcdm_rx_ring, &s_lcdm_rx_head, &s_lcdm_rx_tail,
                        &s_lcdm_rx_overflow_count, byte);
}

static bool lcdm_rx_ring_pop(uint8_t *byte)
{
  uint32_t primask;

  primask = app_irq_save();
  bool popped = LcdmRxRing_Pop(s_lcdm_rx_ring, &s_lcdm_rx_head, &s_lcdm_rx_tail, byte);
  app_irq_restore(primask);
  return popped;
}
#endif

static void lcdm_runtime_uart_set_baud(uint32_t baud)
{
  if (s_lcdm_runtime_uart_ready)
  {
    (void)HAL_UART_DeInit(&s_lcdm_runtime_uart);
  }

  s_lcdm_runtime_uart.Instance = USART1;
  s_lcdm_runtime_uart.Init.BaudRate = baud;
  s_lcdm_runtime_uart.Init.WordLength = UART_WORDLENGTH_8B;
  s_lcdm_runtime_uart.Init.StopBits = UART_STOPBITS_1;
  s_lcdm_runtime_uart.Init.Parity = UART_PARITY_NONE;
  s_lcdm_runtime_uart.Init.Mode = UART_MODE_TX_RX;
  s_lcdm_runtime_uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  s_lcdm_runtime_uart.Init.OverSampling = UART_OVERSAMPLING_16;

  if (HAL_UART_Init(&s_lcdm_runtime_uart) != HAL_OK)
  {
    APP_ErrorHandler();
  }
  s_lcdm_runtime_uart_ready = true;
  s_pa7_tjc_baud = baud;
#if SERVO_TJC_RX_ENABLE
  lcdm_rx_ring_reset();
  USART1->CR1 |= USART_CR1_RXNEIE;
  USART1->CR3 |= USART_CR3_EIE;
  HAL_NVIC_SetPriority(USART1_IRQn, 1, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
#endif
}

void LCDM_Runtime_IRQHandler(void)
{
#if SERVO_TJC_RX_ENABLE
  uint32_t sr = USART1->SR;

  if ((sr & (USART_SR_RXNE | USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) != 0U)
  {
    uint8_t byte = (uint8_t)(USART1->DR & 0xFFU);
    if ((sr & USART_SR_RXNE) != 0U)
    {
      lcdm_rx_ring_push(byte);
      s_pa7_tjc_last_rx_byte = byte;
      s_pa7_tjc_rx_byte_count++;
    }
    if ((sr & (USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) != 0U)
    {
      s_pa7_tjc_rx_frame_error_count++;
    }
  }
#endif
}
#endif

#if (!SERVO_ENABLE_LCDM_RUNTIME_UI_TEST) || SERVO_TJC_SOFT_TX
static bool pb2_tjc_rx_is_high(void)
{
  return ((GPIOB->IDR & GPIO_PIN_2) != 0U);
}

static uint32_t systick_elapsed_since(uint32_t *previous)
{
  uint32_t elapsed;
  uint32_t current = SysTick->VAL;
  uint32_t reload = SysTick->LOAD + 1U;

  if (*previous >= current)
  {
    elapsed = *previous - current;
  }
  else
  {
    elapsed = *previous + (reload - current);
  }

  *previous = current;
  return elapsed;
}
#endif

static void pa7_tjc_delay_ms_with_led(uint32_t ms)
{
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
  uint32_t start_ms = HAL_GetTick();
  uint32_t last_led_elapsed = UINT32_MAX;

  while ((uint32_t)(HAL_GetTick() - start_ms) < ms)
  {
    uint32_t elapsed_ms = (uint32_t)(HAL_GetTick() - start_ms);
    if ((elapsed_ms < ms) && (elapsed_ms != last_led_elapsed))
    {
      uint32_t phase = (s_pa7_tjc_rx_byte_count != 0U) ? (elapsed_ms % 120U) : (elapsed_ms % 500U);
      uint32_t on_ms = (s_pa7_tjc_rx_byte_count != 0U) ? 20U : 40U;

      if (phase < on_ms)
      {
        GPIOA->BRR = GPIO_PIN_5;
      }
      else
      {
        GPIOA->BSRR = GPIO_PIN_5;
      }
      last_led_elapsed = elapsed_ms;
    }

    lcdm_runtime_service_motor_control(R04_SERVICE_CONTEXT_WAIT);
    if ((uint32_t)(HAL_GetTick() - start_ms) < ms)
    {
      __WFI();
    }
  }
  lcdm_runtime_service_motor_control(R04_SERVICE_CONTEXT_WAIT);
#else
  for (uint32_t i = 0; i < ms; i++)
  {
    uint32_t phase = (s_pa7_tjc_rx_byte_count != 0U) ? (i % 120U) : (i % 500U);
    uint32_t on_ms = (s_pa7_tjc_rx_byte_count != 0U) ? 20U : 40U;

    if (phase < on_ms)
    {
      GPIOA->BRR = GPIO_PIN_5;
    }
    else
    {
      GPIOA->BSRR = GPIO_PIN_5;
    }
    wait_systick_ticks(SystemCoreClock / 1000U);
  }
#endif
}

static void pb2_tjc_clear_rx_errors(void)
{
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST && SERVO_TJC_RX_ENABLE
  volatile uint32_t sr;
  volatile uint32_t dr;

  if (!s_lcdm_runtime_uart_ready)
  {
    return;
  }

  sr = USART1->SR;
  if ((sr & (USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)) != 0U)
  {
    dr = USART1->DR;
    (void)sr;
    (void)dr;
    s_lcdm_runtime_uart.ErrorCode = HAL_UART_ERROR_NONE;
    s_pa7_tjc_rx_frame_error_count++;
  }
#endif
}

static void pb2_tjc_drain_rx(void)
{
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST && SERVO_TJC_RX_ENABLE
  if (!s_lcdm_runtime_uart_ready)
  {
    return;
  }

  pb2_tjc_clear_rx_errors();
  while ((USART1->SR & USART_SR_RXNE) != 0U)
  {
    uint8_t byte = (uint8_t)(USART1->DR & 0xFFU);
    lcdm_rx_ring_push(byte);
    pb2_tjc_clear_rx_errors();
  }
#endif
}

static bool pb2_tjc_read_byte(uint8_t *value, uint32_t timeout_ms)
{
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST && SERVO_TJC_RX_ENABLE
  uint32_t start = HAL_GetTick();

  do
  {
    pb2_tjc_clear_rx_errors();
    pb2_tjc_drain_rx();
    if (lcdm_rx_ring_pop(value))
    {
      return true;
    }
  } while ((uint32_t)(HAL_GetTick() - start) < timeout_ms);

  return false;
#elif SERVO_TJC_RX_ENABLE
  uint32_t bit_ticks = SystemCoreClock / s_pa7_tjc_baud;
  uint32_t timeout_ticks = (SystemCoreClock / 1000U) * timeout_ms;
  uint32_t elapsed = 0U;
  uint32_t previous = SysTick->VAL;
  uint8_t byte = 0U;
  bool was_high = pb2_tjc_rx_is_high();

  while (elapsed < timeout_ticks)
  {
    bool is_high = pb2_tjc_rx_is_high();
    if (was_high && !is_high)
    {
      uint32_t primask = app_irq_save();
      wait_systick_ticks(bit_ticks + (bit_ticks / 2U));
      for (uint32_t bit = 0U; bit < 8U; bit++)
      {
        if (pb2_tjc_rx_is_high())
        {
          byte |= (uint8_t)(1U << bit);
        }
        wait_systick_ticks(bit_ticks);
      }

      if (!pb2_tjc_rx_is_high())
      {
        app_irq_restore(primask);
        s_pa7_tjc_rx_frame_error_count++;
        return false;
      }

      app_irq_restore(primask);
      *value = byte;
      s_pa7_tjc_last_rx_byte = byte;
      s_pa7_tjc_rx_byte_count++;
      return true;
    }

    was_high = is_high;
    elapsed += systick_elapsed_since(&previous);
  }

  return false;
#else
  (void)value;
  (void)timeout_ms;
  return false;
#endif
}

#if SERVO_ENABLE_PA7_TJC_TEST
static void pb2_tjc_poll_rx_ms(uint32_t ms)
{
  uint32_t start_count = s_pa7_tjc_rx_byte_count;
  for (uint32_t i = 0; i < ms; i++)
  {
    uint8_t byte;
    while (pb2_tjc_read_byte(&byte, 1U))
    {
    }
    if (s_pa7_tjc_rx_byte_count != start_count)
    {
      GPIOA->BRR = GPIO_PIN_5;
    }
  }
}
#endif

#if (!SERVO_ENABLE_LCDM_RUNTIME_UI_TEST) || SERVO_TJC_SOFT_TX
static void pa7_tjc_soft_tx_init(void)
{
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  GPIOA->BSRR = GPIO_PIN_7;
  gpio.Pin = GPIO_PIN_7;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &gpio);
}

static void pa7_tjc_write_byte(uint8_t value)
{
  uint32_t bit_ticks = SystemCoreClock / s_pa7_tjc_baud;

  GPIOA->BRR = GPIO_PIN_7;
  wait_systick_ticks(bit_ticks);

  for (uint32_t bit = 0U; bit < 8U; bit++)
  {
    if ((value & (1U << bit)) != 0U)
    {
      GPIOA->BSRR = GPIO_PIN_7;
    }
    else
    {
      GPIOA->BRR = GPIO_PIN_7;
    }
    wait_systick_ticks(bit_ticks);
  }

  GPIOA->BSRR = GPIO_PIN_7;
  wait_systick_ticks(bit_ticks);
}
#endif

static void pa7_tjc_write_cmd(const char *cmd)
{
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST && !SERVO_TJC_SOFT_TX
  static const uint8_t end_bytes[3] = {0xFFU, 0xFFU, 0xFFU};
  const char *cursor = cmd;
  size_t remaining = strlen(cmd);
  pb2_tjc_drain_rx();
  while (remaining > 0U)
  {
    uint16_t chunk = (remaining > 4U) ? 4U : (uint16_t)remaining;
    (void)HAL_UART_Transmit(&s_lcdm_runtime_uart, (uint8_t *)cursor, chunk, LCDM_TJC_TX_TIMEOUT_MS);
    cursor += chunk;
    remaining -= chunk;
    lcdm_runtime_service_motor_control(R04_SERVICE_CONTEXT_UART);
  }
  (void)HAL_UART_Transmit(&s_lcdm_runtime_uart, (uint8_t *)end_bytes, sizeof(end_bytes), 20U);
  lcdm_runtime_wait_ms_with_control(LCDM_TJC_CMD_GAP_MS);
  pb2_tjc_drain_rx();
#else
  while (*cmd != '\0')
  {
    pa7_tjc_write_byte((uint8_t)*cmd);
    cmd++;
  }

  pa7_tjc_write_byte(0xFFU);
  pa7_tjc_write_byte(0xFFU);
  pa7_tjc_write_byte(0xFFU);
#endif
}

static void pa7_tjc_send_baud_cmds(uint32_t source_baud, uint32_t target_baud)
{
  char cmd[24];

  s_pa7_tjc_baud = source_baud;
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST && !SERVO_TJC_SOFT_TX
  lcdm_runtime_uart_set_baud(source_baud);
#endif
  pa7_tjc_write_cmd("bkcmd=0");
  (void)lcdm_snprintf(cmd, sizeof(cmd), "bauds=%lu", (unsigned long)target_baud);
  pa7_tjc_write_cmd(cmd);
  (void)lcdm_snprintf(cmd, sizeof(cmd), "baud=%lu", (unsigned long)target_baud);
  pa7_tjc_write_cmd(cmd);
  pa7_tjc_delay_ms_with_led(50U);
}

static void pa7_tjc_try_recovery_baud(uint32_t source_baud, uint32_t target_baud)
{
  if ((source_baud == 0U) ||
      ((source_baud == target_baud) && (target_baud != LCDM_TJC_BAUD)) ||
      (source_baud == LCDM_TJC_BAUD))
  {
    return;
  }
  pa7_tjc_send_baud_cmds(source_baud, target_baud);
}

static void pa7_tjc_force_default_baud(void)
{
  pa7_tjc_try_recovery_baud(9600U, LCDM_TJC_BAUD);
  pa7_tjc_try_recovery_baud(LCDM_TJC_RECOVERY_BAUD, LCDM_TJC_BAUD);
  pa7_tjc_try_recovery_baud(LCDM_TJC_RECOVERY_BAUD2, LCDM_TJC_BAUD);
  pa7_tjc_send_baud_cmds(LCDM_TJC_BAUD, LCDM_TJC_BAUD);

  s_pa7_tjc_baud = LCDM_TJC_BAUD;
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST && !SERVO_TJC_SOFT_TX
  lcdm_runtime_uart_set_baud(LCDM_TJC_BAUD);
#endif
  pa7_tjc_write_cmd("bkcmd=0");
  pa7_tjc_delay_ms_with_led(80U);
}

static void pa7_tjc_disable_hmi_touch_objects(void)
{
  char cmd[16];

  for (uint8_t retry = 0U; retry < 3U; retry++)
  {
    pa7_tjc_write_cmd("tsw 255,0");
  }

  for (uint8_t id = 0U; id < 64U; id++)
  {
    (void)lcdm_snprintf(cmd, sizeof(cmd), "tsw %u,0", (unsigned)id);
    pa7_tjc_write_cmd(cmd);
  }
}

static void pa7_tjc_runtime_init_display(void)
{
  pa7_tjc_write_cmd("bkcmd=0");
  pa7_tjc_write_cmd("dim=100");
  pa7_tjc_write_cmd("page 0");
  pa7_tjc_delay_ms_with_led(250U);
  pa7_tjc_write_cmd("ref_stop");
  pa7_tjc_write_cmd("vis 255,0");
  pa7_tjc_disable_hmi_touch_objects();
  pa7_tjc_write_cmd("sendxy=1");
}

#if SERVO_ENABLE_PA7_TJC_TEST
static void pa7_tjc_set_num(const char *obj, int32_t value)
{
  char cmd[32];
  (void)lcdm_snprintf(cmd, sizeof(cmd), "%s.val=%ld", obj, (long)value);
  pa7_tjc_write_cmd(cmd);
}

static void pa7_tjc_set_text(const char *obj, const char *value)
{
  char cmd[48];
  (void)lcdm_snprintf(cmd, sizeof(cmd), "%s.txt=\"%s\"", obj, value);
  pa7_tjc_write_cmd(cmd);
}

static void pa7_tjc_send_home_layout(uint16_t step)
{
  uint16_t target = (uint16_t)((step * 7U) % 101U);
  uint16_t feedback = (uint16_t)((target + 93U) % 101U);
  int16_t error = (int16_t)target - (int16_t)feedback;
  int16_t duty = (int16_t)((error >= 0) ? (error * 8) : (error * 8));

  if (duty > 850)
  {
    duty = 850;
  }
  else if (duty < -850)
  {
    duty = -850;
  }

  pa7_tjc_set_num("n0", 900 + ((step * 13U) % 1201U));
  pa7_tjc_set_num("n1", (uint16_t)(600U + ((uint32_t)target * 2895U) / 100U));
  pa7_tjc_set_num("n2", (uint16_t)(600U + ((uint32_t)feedback * 2895U) / 100U));
  pa7_tjc_set_num("n3", error);
  pa7_tjc_set_num("n4", duty);
  pa7_tjc_set_num("n5", 3300);
  pa7_tjc_set_num("j0", target);
  pa7_tjc_set_num("j1", feedback);
  pa7_tjc_set_num("j2", (duty >= 0) ? duty / 10 : -duty / 10);
  pa7_tjc_set_text("t0", (step & 1U) ? "DRV" : "HLD");
  pa7_tjc_set_text("t1", (s_pa7_tjc_rx_byte_count != 0U) ? "RX" : "WT");
}

static void pa7_tjc_send_param_layout(uint16_t step)
{
  pa7_tjc_set_num("n10", 900);
  pa7_tjc_set_num("n11", 1500);
  pa7_tjc_set_num("n12", 2100);
  pa7_tjc_set_num("n13", 600);
  pa7_tjc_set_num("n14", 2048);
  pa7_tjc_set_num("n15", 3495);
  pa7_tjc_set_num("n16", 2 + (step % 4U));
  pa7_tjc_set_num("n17", 8);
  pa7_tjc_set_num("n18", 850);
  pa7_tjc_set_num("n19", 160);
}

static void run_pa7_tjc_test(void)
{
  GPIO_InitTypeDef gpio = {0};
  uint16_t step = 0U;

  Board_Init();

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  pa7_tjc_soft_tx_init();

  gpio.Pin = GPIO_PIN_2;
  gpio.Mode = GPIO_MODE_INPUT;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &gpio);

  __disable_irq();
  while (1)
  {
    pa7_tjc_write_cmd("bkcmd=3");
    pa7_tjc_write_cmd("dim=100");

    pa7_tjc_write_cmd("page 0");
    pb2_tjc_poll_rx_ms(30U);
    for (uint32_t i = 0; i < 12U; i++)
    {
      pa7_tjc_send_home_layout(step++);
      pb2_tjc_poll_rx_ms(30U);
      pa7_tjc_delay_ms_with_led(120U);
    }

    pa7_tjc_write_cmd("page 1");
    pb2_tjc_poll_rx_ms(30U);
    for (uint32_t i = 0; i < 6U; i++)
    {
      pa7_tjc_send_param_layout(step++);
      pb2_tjc_poll_rx_ms(30U);
      pa7_tjc_delay_ms_with_led(200U);
    }
  }
}
#endif

#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
#define LCDM_COLOR_BLACK        0U
#define LCDM_COLOR_BLUE         31U
#define LCDM_COLOR_GREEN        2016U
#define LCDM_COLOR_CYAN         2047U
#define LCDM_COLOR_RED          63488U
#define LCDM_COLOR_YELLOW       65504U
#define LCDM_COLOR_WHITE        65535U
#define LCDM_COLOR_GRAY         33808U
#define LCDM_COLOR_DARK_GRAY    16904U
#define LCDM_COLOR_NAVY         16U
#define LCDM_COLOR_SOFT_BLUE    1055U
#define LCDM_COLOR_ROW_ALT      61374U

#define LCDM_ARRAY_COUNT(a)     (sizeof(a) / sizeof((a)[0]))
#define LCDM_W                  480U
#define LCDM_H                  272U
#define LCDM_TITLE_H            32U
#define LCDM_FOOTER_Y           240U
#define LCDM_FOOTER_H           32U
#define LCDM_FOOTER_SEG_W       (LCDM_W / 3U)
#define LCDM_ROW_BG_X           18U
#define LCDM_ROW_X              26U
#define LCDM_ROW_W              444U
#define LCDM_ROW_NAME_W         230U
#define LCDM_ROW_VALUE_X        286U
#define LCDM_ROW_VALUE_W        152U
#define LCDM_ROW_Y              42U
#define LCDM_ROW_H              36U
#define LCDM_ROW_STEP           38U
#define LCDM_VISIBLE_ROWS       5U
#define LCDM_MENU_GRID_X        26U
#define LCDM_MENU_GRID_Y        40U
#define LCDM_MENU_CELL_W        196U
#define LCDM_MENU_CELL_H        36U
#define LCDM_MENU_COL_STEP      232U
#define LCDM_MENU_ROW_STEP      39U
#define LCDM_MENU_ROWS          5U
#define LCDM_MENU_COLS          2U
#define LCDM_MENU_VISIBLE_COUNT (LCDM_MENU_ROWS * LCDM_MENU_COLS)
#define LCDM_MENU_ROW_Y         LCDM_MENU_GRID_Y
#define LCDM_MENU_ROW_H         LCDM_MENU_CELL_H
#define LCDM_MENU_ROW_NONE      0xFFU
#define LCDM_TOUCH_Y_SLOP       8U
#define LCDM_FOOTER_TOUCH_Y     232U
#define LCDM_ADC_TEST_MIN_RAW   213U
#define LCDM_ADC_TEST_MAX_RAW   3900U
#define LCDM_ADC_TEST_OFF_BAND  12U
#define LCDM_ADC_TEST_CENTER_RAW ((LCDM_ADC_TEST_MIN_RAW + LCDM_ADC_TEST_MAX_RAW) / 2U)
#define LCDM_SERVO_INPUT_MID_US 1500U
#define LCDM_SERVO_WORK_LOW_MV  250U
#define LCDM_SERVO_WORK_MID_MV  1650U
#define LCDM_SERVO_WORK_HIGH_MV 3050U
#define LCDM_SERVO_STATE_NO_PWM 0U
#define LCDM_SERVO_STATE_HOLD   1U
#define LCDM_SERVO_STATE_DRIVE  2U
#define LCDM_SERVO_STATE_DIR_ALARM 4U
#define LCDM_SERVO_STATE_LOW_LIMIT 5U
#define LCDM_SERVO_STATE_HIGH_LIMIT 6U
#define LCDM_SERVO_STATE_RANGE_OFF 7U
#define LCDM_SERVO_STATE_ADC_LOST 8U
#define LCDM_SERVO_STATE_BRAKE  9U
#define LCDM_SERVO_STATE_STARTUP_LOCK 10U
#define LCDM_SERVO_STATE_VDD_LOW 11U
#define LCDM_SERVO_RANGE_RELEASE   0U
#define LCDM_SERVO_RANGE_LOCK      1U
#define LCDM_STARTUP_PARAM_RANGE_MODE 0U
#define LCDM_STARTUP_PARAM_INPUT_STABLE_BAND 3U
#define LCDM_STARTUP_PARAM_CMD_DEADBAND 4U
#define LCDM_PWM_SOURCE_EXTERNAL 0U
#define LCDM_PWM_SOURCE_INTERNAL 1U
#if SERVO_ENABLE_INTERNAL_STEP_TEST
#define LCDM_SERVO_DIR_CHECK_MIN_DUTY 16
#define LCDM_SERVO_DIR_CHECK_MIN_ERROR 2U
#define LCDM_SERVO_DIR_CHECK_TRIP_COUNT 3U
#else
#define LCDM_SERVO_DIR_CHECK_MIN_DUTY 180
#define LCDM_SERVO_DIR_CHECK_MIN_ERROR 60U
#define LCDM_SERVO_DIR_CHECK_TRIP_COUNT 80U
#endif
#define LCDM_SERVO_DIR_CHECK_MIN_STEP 1U
#define LCDM_SERVO_DIR_CHECK_MAX_STEP 8U
#define LCDM_SERVO_ADC_NOISE_BAND 3U
#define LCDM_SERVO_ADC_DISPLAY_QUIET_BAND 12U
#define LCDM_SERVO_ADC_JUMP_BAND 36U
#define LCDM_SERVO_ADC_JUMP_CONFIRM 3U
#define LCDM_SERVO_CMD_HOLD_EXIT_EXTRA 3U
#define LCDM_SERVO_CMD_MOTION_EXIT_EXTRA 12U
#define LCDM_SERVO_PWM_CMD_DIRECT_US 8U
#define LCDM_SERVO_PWM_CMD_FINE_US 3U
#define LCDM_SERVO_PWM_CMD_FINE_CLUSTER_US 2U
#define LCDM_SERVO_PWM_CMD_REPEAT_CLUSTER_US 1U
#define LCDM_SERVO_PWM_CMD_FINE_COUNT 2U
#define LCDM_SERVO_PWM_CMD_REPEAT_COUNT 6U
#define LCDM_SERVO_FORCE_LOCK_MODE 1U
#define LCDM_SERVO_LOCK_MIN_DUTY 360U
#define LCDM_SERVO_CMD_MIN_DUTY 90U
#define LCDM_SERVO_CMD_REVERSE_LIMIT 75
#define LCDM_SERVO_CMD_DECEL_MIN 120U
#define LCDM_SERVO_CMD_DECEL_DIV 5U
#define LCDM_SERVO_CMD_DECEL_MAX 360U
#define LCDM_SERVO_CMD_FINE_BAND 32U
#define LCDM_SERVO_CMD_TAIL_STEP 20U
#define LCDM_SERVO_CMD_CRUISE_VEL 10U
#define LCDM_SERVO_CMD_BRAKE_GAIN 7U
#define LCDM_SERVO_FAST_FULL_ERROR 820U
#define LCDM_SERVO_CMD_ARRIVE_BAND 18U
#define LCDM_SERVO_CMD_SETTLE_BAND 96U
#define LCDM_SERVO_CMD_SETTLE_COUNT 18U
#define LCDM_SERVO_TRAJ_MAX_VEL_Q4 416
#define LCDM_SERVO_TRAJ_ACCEL_Q4 36
#define LCDM_SERVO_TRAJ_TARGET_TOL_Q4 48
#define LCDM_SERVO_POS_K_SHIFT 2U
#define LCDM_SERVO_VEL_K_NUM 3
#define LCDM_SERVO_OBS_POS_DIV_SLOW 3
#define LCDM_SERVO_OBS_VEL_DIV_SLOW 12
#define LCDM_SERVO_OBS_POS_DIV_FAST 2
#define LCDM_SERVO_OBS_VEL_DIV_FAST 7
#define LCDM_SERVO_OBS_FAST_RESIDUAL_Q4 128
#define LCDM_SERVO_HOLD_BAND 18U
#define LCDM_SERVO_HOLD_VEL_Q4 36
#define LCDM_SERVO_HOLD_EXIT_BAND 34U
#define LCDM_SERVO_HOLD_EXIT_COUNT 1U
#define LCDM_SERVO_TERMINAL_BAND 120U
#define LCDM_SERVO_TERMINAL_FINE_BAND 24U
#define LCDM_SERVO_TERMINAL_VREF_Q4 72
#define LCDM_SERVO_TERMINAL_FINE_VREF_Q4 24
#define LCDM_SERVO_LONG_MOVE_ERROR 1200U
#define LCDM_SERVO_MID_MOVE_ERROR 700U
#define LCDM_SERVO_LONG_TERMINAL_BAND 180U
#define LCDM_SERVO_LONG_TERMINAL_FINE_BAND 32U
#define LCDM_SERVO_LONG_TERMINAL_VREF_Q4 56
#define LCDM_SERVO_LONG_TERMINAL_FINE_VREF_Q4 18
#define LCDM_SERVO_MID_TERMINAL_BAND 150U
#define LCDM_SERVO_MID_TERMINAL_FINE_BAND 28U
#define LCDM_SERVO_MID_TERMINAL_VREF_Q4 64
#define LCDM_SERVO_MID_TERMINAL_FINE_VREF_Q4 20
#define LCDM_SERVO_APPROACH_BRAKE_VEL_Q4 40
#define LCDM_SERVO_APPROACH_BRAKE_GAIN 4U
#define LCDM_SERVO_APPROACH_BRAKE_MAX_BAND 520U
#define LCDM_SERVO_APPROACH_BRAKE_TAIL_COUNT 12U
#define LCDM_SERVO_APPROACH_BRAKE_TAIL_BAND 72U
#define LCDM_SERVO_APPROACH_BRAKE_TAIL_VEL_Q4 8
#define LCDM_SERVO_APPROACH_BRAKE_TAIL_DUTY 80
#define LCDM_SERVO_OVERSHOOT_BRAKE_BAND 180U
#define LCDM_SERVO_OVERSHOOT_BRAKE_VEL_Q4 16
#define LCDM_SERVO_OVERSHOOT_RETURN_DUTY 360
#define LCDM_SERVO_OVERSHOOT_RETURN_NEAR_BAND 48U
#define LCDM_SERVO_OVERSHOOT_RETURN_NEAR_DUTY 180
#define LCDM_SERVO_OVERSHOOT_QUIET_BAND 24U
#define LCDM_SERVO_OVERSHOOT_QUIET_VEL_Q4 12
#define LCDM_SERVO_OVERSHOOT_STUCK_BAND 24U
#define LCDM_SERVO_OVERSHOOT_STUCK_VEL_Q4 16
#define LCDM_SERVO_OVERSHOOT_STUCK_COUNT 18U
#define LCDM_SERVO_OVERSHOOT_STUCK_IMPROVE 3U
#define LCDM_SERVO_TERMINAL_SETTLE_BAND 24U
#define LCDM_SERVO_TERMINAL_SETTLE_DUTY 80
#define LCDM_SERVO_TERMINAL_LOW_DUTY_BRAKE_BAND 160U
#define LCDM_SERVO_TERMINAL_LOW_DUTY_BRAKE 90
#define LCDM_SERVO_OUT_SLEW 80
#define LCDM_SERVO_MOVING_FF_DUTY 120
#define LCDM_SERVO_REVERSE_DEAD_MS 8U
#define LCDM_SERVO_REVERSE_MIN_DUTY 180
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST && (SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE < LCDM_SERVO_REVERSE_MIN_DUTY)
#error Motion-phase brake hold must meet the H-bridge reversal threshold
#endif
#define LCDM_SERVO_TRACK_ERR_LIMIT_Q4 640
#define LCDM_SERVO_HOLD_QUIET_EXTRA 12U
#define LCDM_SERVO_HOLD_CONFIRM_NEAR 2U
#define LCDM_SERVO_HOLD_PULSE_GAIN 4U
#define LCDM_SERVO_HOLD_BRAKE_EXTRA 24U
#define LCDM_SERVO_HOLD_DRIVE_MIN_DUTY 420U
#define LCDM_SERVO_HOLD_ANCHOR_BAND 12U
#define LCDM_SERVO_FIXED_HOLD_BAND 18U
#define LCDM_SERVO_HOLD_RELEASE_BAND 16U
#define LCDM_SERVO_HOLD_QUIET_DRIFT_BAND 18U
#define LCDM_SERVO_HOLD_QUIET_DRIFT_VEL_Q4 16U
#define LCDM_SERVO_STATIC_LOCK_ERROR 18U
#define LCDM_SERVO_STATIC_LOCK_FULL_ERROR 96U
#define LCDM_SERVO_STATIC_LOCK_MIN_DUTY 520U
#define LCDM_SERVO_LOCK_BASE_DUTY 300U
#define LCDM_SERVO_LOCK_LIGHT_BASE_DUTY 224U
#define LCDM_SERVO_MICRO_HOLD_BAND 6U
#define LCDM_SERVO_V4_DISTURB_EXTRA_BAND 8U
#define LCDM_SERVO_V4_DISTURB_CONFIRM 2U
#define LCDM_SERVO_V3_PHASE_IDLE 0U
#define LCDM_SERVO_V3_PHASE_HOLD 1U
#define LCDM_SERVO_V3_PHASE_ACCEL 2U
#define LCDM_SERVO_V3_PHASE_TRACK 3U
#define LCDM_SERVO_V3_PHASE_BRAKE 4U
#define LCDM_SERVO_V3_PHASE_RETURN 5U
#define LCDM_SERVO_V3_PHASE_LOCK 6U
#define LCDM_SERVO_V3_EVENT_DRIVE 12U
#define LCDM_SERVO_V3_EVENT_DECEL 13U
#define LCDM_SERVO_V3_EVENT_BRAKE 14U
#define LCDM_SERVO_V3_EVENT_RETURN 15U
#define LCDM_SERVO_V3_EVENT_LOCK 16U
#define LCDM_SERVO_V3_EVENT_RETURN_DAMP 17U
#define LCDM_SERVO_V3_EVENT_CROSS_BRAKE 18U
#define LCDM_SERVO_EVENT_ADC_INVALID 19U
#define LCDM_SERVO_EVENT_INPUT_LOST 20U
#define LCDM_SERVO_EVENT_INPUT_RANGE 21U
#define LCDM_SERVO_EVENT_STARTUP_LOCK 22U
#define LCDM_SERVO_EVENT_VDD_LOW 23U
#define LCDM_SERVO_V3_MIN_BRAKE_BAND 160U
#define LCDM_SERVO_V3_BRAKE_VEL_GAIN 3U
#define LCDM_SERVO_V3_BRAKE_MAX_BAND 620U
#define LCDM_SERVO_V3_BRAKE_RELEASE_VEL_Q4 28
#define LCDM_SERVO_V3_BRAKE_MIN_VEL_Q4 32
#define LCDM_SERVO_V3_BRAKE_HOLD_VEL_Q4 68
#define LCDM_SERVO_V3_MOTION_HOLD_BAND 16U
#define LCDM_SERVO_V3_MOTION_HOLD_VEL_Q4 28
#define LCDM_SERVO_V3_RETURN_MIN_DUTY 80U
#define LCDM_SERVO_V3_RETURN_MAX_DUTY 360U
#define LCDM_SERVO_V3_RETURN_NEAR_DUTY 105U
#define LCDM_SERVO_V3_BRAKE_REVERSE_MAX_DUTY 260U
#define LCDM_SERVO_V3_RETURN_DAMP_BASE_BAND 18U
#define LCDM_SERVO_V3_RETURN_DAMP_VEL_DIV 3U
#define LCDM_SERVO_V3_RETURN_DAMP_MAX_BAND 92U
#define LCDM_SERVO_V3_RETURN_DAMP_MIN_VEL_Q4 24
#define LCDM_SERVO_V3_CROSS_BRAKE_MAX_BAND 220U
#define LCDM_SERVO_V3_CROSS_BRAKE_MIN_VEL_Q4 48
#define LCDM_SERVO_V3_OVERSHOOT_HOLD_BAND 240U
#define LCDM_SERVO_APPROACH_DUTY_MIN 240U
#define LCDM_SERVO_APPROACH_DUTY_MAX 640U
#define LCDM_SERVO_APPROACH_DUTY_BAND 620U
#define LCDM_SERVO_V3_LOCK_MAX_DUTY 930U
#define LCDM_SERVO_V6_SETTLE_COUNT 2U
#define LCDM_SERVO_V6_BRAKE_CONFIRM_COUNT 2U
#define LCDM_SERVO_V6_LOCK_RELEASE_COUNT 3U
#define LCDM_SERVO_V6_LOCK_GAIN 8U
#define LCDM_SERVO_V6_BRAKE_VEL_DUTY_DIV 3U
#define LCDM_SERVO_V6_DRIVE_ERR_GAIN 2U
#define LCDM_SERVO_V7_DRIVE_ERR_DIV 4U
#define LCDM_SERVO_V7_LOAD_CONFIRM_MS 30U
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
#define LCDM_SERVO_CUSTOMER_STEP_US SERVO_LCDM_MOTION_PHASE_STEP_US
#else
#define LCDM_SERVO_CUSTOMER_STEP_US 400U
#endif
#define LCDM_SERVO_CUSTOMER_DRIVE_MS 7U
#define LCDM_SERVO_CUSTOMER_BRAKE_MS 2U
#define LCDM_SERVO_CUSTOMER_TAIL_MS 3U
#define LCDM_SERVO_CUSTOMER_COAST_MS 24U
#define LCDM_SERVO_CUSTOMER_DRIVE_DUTY 930U
#define LCDM_SERVO_CUSTOMER_BRAKE_DUTY 360U
#define LCDM_SERVO_CUSTOMER_TAIL_DUTY 220U
#define LCDM_SERVO_TARGET_ADC_VDD_MV 3300U
#define LCDM_SERVO_PD_P_SHIFT 7U
#define LCDM_SERVO_PD_D_SHIFT 4U
#define LCDM_SERVO_ADC_LOST_LOW_COUNT 30U
#define LCDM_SERVO_ADC_LOST_HIGH_COUNT 4065U
#define LCDM_SERVO_ADC_LOST_TRIP_COUNT 6U
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
#define LCDM_SERVO_FW_TAG " V10.6R10R16P"
#elif SERVO_ENABLE_INTERNAL_STEP_TEST
#if SERVO_R01_EXPLICIT_ARM
#define LCDM_SERVO_FW_TAG " V10.6SIMB2R30D"
#elif SERVO_DIRECTION_PROBE
#if SERVO_DIRECTION_PULSE_US == 120
#define LCDM_SERVO_FW_TAG " V10.6SIMB2P120F"
#elif SERVO_DIRECTION_PULSE_US == 160
#if defined(SERVO_ADC_PAIR_TIME_TAG) && (SERVO_ADC_PAIR_TIME_TAG != 0)
#define LCDM_SERVO_FW_TAG " V10.6SIMB2P160H"
#elif defined(SERVO_VREFINT_SETTLE_FIX) && (SERVO_VREFINT_SETTLE_FIX != 0)
#define LCDM_SERVO_FW_TAG " V10.6SIMB2P160G"
#else
#define LCDM_SERVO_FW_TAG " V10.6SIMB2P160F"
#endif
#else
#define LCDM_SERVO_FW_TAG " V10.6SIMB2P80F"
#endif
#elif SERVO_HBRIDGE_FORCE_COAST
#define LCDM_SERVO_FW_TAG " V10.6SIMB2C"
#else
#define LCDM_SERVO_FW_TAG " V10.6SIMB2"
#endif
#define LCDM_SERVO_INTERNAL_TEST_MAX_DUTY SERVO_R01_TEST_MAX_DUTY
#elif SERVO_HBRIDGE_FORCE_COAST
#define LCDM_SERVO_FW_TAG " V10.6SIMB2C"
#else
#define LCDM_SERVO_FW_TAG " V10.6SIMB2"
#endif
#define LCDM_REG_PARAM_VMAX 0U
#define LCDM_REG_PARAM_ACCEL 1U
#define LCDM_REG_PARAM_FF 2U
#define LCDM_REG_PARAM_KV 3U
#define LCDM_REG_PARAM_SLEW 4U
#define LCDM_BRAKE_PARAM_MIN_BAND 0U
#define LCDM_BRAKE_PARAM_VEL_GAIN 1U
#define LCDM_BRAKE_PARAM_MAX_BAND 2U
#define LCDM_BRAKE_PARAM_MIN_VEL 3U
#define LCDM_BRAKE_PARAM_HOLD_VEL 4U
#define LCDM_HOLD_PARAM_BAND 0U
#define LCDM_HOLD_PARAM_VEL 1U
#define LCDM_HOLD_PARAM_RELEASE 2U
#define LCDM_HOLD_PARAM_LOCK_MIN 3U
#define LCDM_HOLD_PARAM_LOCK_MAX 4U
#ifndef LCDM_TJC_BAUD
#define LCDM_TJC_BAUD           9600U
#endif
#ifndef LCDM_TJC_RECOVERY_BAUD
#define LCDM_TJC_RECOVERY_BAUD  38400U
#endif

typedef enum
{
  LCDM_PAGE_MAIN = 0,
  LCDM_PAGE_MENU = 1,
  LCDM_PAGE_OUTPUT = 10,
  LCDM_PAGE_STEP = 13,
  LCDM_PAGE_CAL = 20,
  LCDM_PAGE_REG = 30,
  LCDM_PAGE_DRIVER = 40,
  LCDM_PAGE_DIAG = 50,
  LCDM_PAGE_STARTUP = 60,
  LCDM_PAGE_TEMPLATE = 70,
  LCDM_PAGE_SAVE = 80,
  LCDM_PAGE_WIRING = 90,
} LcdmRuntimePage;

typedef struct
{
  const char *name;
  const char *unit;
  int32_t value;
  int32_t min;
  int32_t max;
  int32_t step;
} LcdmRuntimeParam;

typedef struct
{
  uint16_t x;
  uint16_t y;
  uint8_t event;
} LcdmRuntimeTouch;

typedef struct
{
  LcdmRuntimePage page;
  uint8_t selected;
  uint16_t monitor_step;
  uint16_t touch_count;
  uint16_t last_x;
  uint16_t last_y;
  uint8_t menu_pressed_row;
  char status[32];
} LcdmRuntimeState;

typedef enum
{
  LCDM_PWM_RANGE_IN = 0,
  LCDM_PWM_RANGE_LOW = 1,
  LCDM_PWM_RANGE_HIGH = 2,
} LcdmPwmRangeState;

static LcdmRuntimeParam s_lcdm_step_params[] = {
  {"Bmin", "cnt", LCDM_SERVO_V3_MIN_BRAKE_BAND, 0, 300, 4},
  {"Bg", "", LCDM_SERVO_V3_BRAKE_VEL_GAIN, 0, 10, 1},
  {"Bmax", "cnt", LCDM_SERVO_V3_BRAKE_MAX_BAND, 40, 700, 10},
  {"Bv", "q4", LCDM_SERVO_V3_BRAKE_MIN_VEL_Q4, 0, 160, 4},
  {"Bhd", "q4", LCDM_SERVO_V3_BRAKE_HOLD_VEL_Q4, 0, 200, 4},
};

static LcdmRuntimeParam s_lcdm_cal_params[] = {
  {"Lo", "mV", LCDM_SERVO_WORK_LOW_MV, 150, 1650, 1},
  {"Md", "mV", LCDM_SERVO_WORK_MID_MV, 150, 3200, 1},
  {"Hi", "mV", LCDM_SERVO_WORK_HIGH_MV, 1650, 3200, 1},
  {"InL", "us", 600, 600, 1499, 1},
  {"InH", "us", 2400, 1501, 2400, 1},
};

static LcdmRuntimeParam s_lcdm_reg_params[] = {
  {"Vmax", "q4", LCDM_SERVO_TRAJ_MAX_VEL_Q4, 120, 800, 8},
  {"Acc", "q4", LCDM_SERVO_TRAJ_ACCEL_Q4, 8, 120, 2},
  {"FF", "", LCDM_SERVO_MOVING_FF_DUTY, 0, 400, 5},
  {"Kv", "", LCDM_SERVO_VEL_K_NUM, 1, 10, 1},
  {"Slew", "", LCDM_SERVO_OUT_SLEW, 20, 240, 5},
};

static LcdmRuntimeParam s_lcdm_driver_params[] = {
  {"Inv", "", 0, 0, 1, 1},
  {"Dir", "", 1, 0, 1, 1},
  {"Hz", "Hz", 1000, 330, 1000, 670},
  {"Max", "", 1000, 0, 1000, 5},
  {"Sta", "", 1000, 0, 1000, 5},
  {"Stm", "ms", 600, 0, 3000, 10},
};

static LcdmRuntimeParam s_lcdm_startup_params[] = {
  {"Rng", "", LCDM_SERVO_RANGE_LOCK, LCDM_SERVO_RANGE_RELEASE, LCDM_SERVO_RANGE_LOCK, 1},
  {"Dly", "ms", 300, 0, 3000, 10},
  {"Stb", "cnt", 4, 1, 10, 1},
  {"Bd", "us", 0, 0, 50, 1},
  {"CDB", "cnt", 1, 0, 120, 1},
};

static LcdmRuntimeParam s_lcdm_template_params[] = {
  {"Hbd", "cnt", LCDM_SERVO_V3_MOTION_HOLD_BAND, 6, 80, 1},
  {"Hvel", "q4", LCDM_SERVO_V3_MOTION_HOLD_VEL_Q4, 0, 120, 2},
  {"Rel", "cnt", LCDM_SERVO_HOLD_RELEASE_BAND, 6, 160, 1},
  {"Lmin", "", LCDM_SERVO_LOCK_LIGHT_BASE_DUTY, 0, 800, 10},
  {"Lmax", "", LCDM_SERVO_V3_LOCK_MAX_DUTY, 100, 1000, 10},
};

static const char *const s_lcdm_menu_text[] = {
  "P10",
  "P31",
  "P20",
  "P30",
  "P40",
  "P50",
  "P60",
  "P70",
  "P80",
  "P90",
};

static uint16_t s_lcdm_last_pwm_pulse_us = 0xFFFFU;
static uint16_t s_lcdm_last_pwm_control_us = 0xFFFFU;
static uint32_t s_lcdm_last_pwm_period_us = 0xFFFFFFFFUL;
static uint16_t s_lcdm_last_servo_target_adc = 0xFFFFU;
static uint16_t s_lcdm_last_servo_target_mv = 0xFFFFU;
static uint16_t s_lcdm_last_servo_feedback_adc = 0xFFFFU;
static int16_t s_lcdm_last_servo_error_adc = 32767;
static int16_t s_lcdm_last_pwm_duty = 32767;
static int8_t s_lcdm_last_pwm_direction = 127;
static uint8_t s_lcdm_last_pwm_state = 0xFFU;
#if SERVO_R01_EXPLICIT_ARM
static uint8_t s_lcdm_last_r01_display_stage = 0xFFU;
static int16_t s_lcdm_last_r01_display_duty = 32767;
#endif
static uint16_t s_lcdm_last_hbridge_frequency_hz;
static int16_t s_lcdm_servo_current_duty;
static uint32_t s_lcdm_servo_slew_tick_ms;
static int8_t s_lcdm_servo_output_dir;
static uint32_t s_lcdm_servo_reverse_dead_until_ms;
static uint8_t s_lcdm_servo_reverse_dead_active;
static int16_t s_lcdm_servo_current_velocity;
static int16_t s_lcdm_servo_ref_velocity;
static uint8_t s_lcdm_servo_current_state;
static LcdmPwmRangeState s_lcdm_servo_current_range = LCDM_PWM_RANGE_IN;
static uint16_t s_lcdm_servo_prev_feedback_adc;
static uint16_t s_lcdm_servo_prev_target_adc;
static uint16_t s_lcdm_servo_dir_bad_count;
static uint8_t s_lcdm_servo_dir_alarm;
static int32_t s_lcdm_servo_prev_motor_invert = -1;
static uint16_t s_lcdm_servo_filtered_feedback_adc;
static uint16_t s_lcdm_servo_last_control_feedback_adc;
static uint16_t s_lcdm_servo_last_target_adc = 0xFFFFU;
static uint16_t s_lcdm_servo_last_control_pulse_us = 0xFFFFU;
static uint16_t s_lcdm_servo_velocity_feedback_adc = 0xFFFFU;
static uint16_t s_lcdm_servo_latched_pulse_us = LCDM_SERVO_INPUT_MID_US;
static uint16_t s_lcdm_servo_candidate_pulse_us = LCDM_SERVO_INPUT_MID_US;
static uint32_t s_lcdm_servo_last_processed_pulse_count;
static uint8_t s_lcdm_servo_latched_pulse_seeded;
static uint8_t s_lcdm_servo_candidate_count;
static uint8_t s_lcdm_servo_filter_seeded;
static uint8_t s_lcdm_servo_hold_active;
static uint8_t s_lcdm_servo_cmd_sensitive;
static uint16_t s_lcdm_last_servo_pwm_window = 0xFFFFU;
static uint16_t s_lcdm_servo_adc_window_min = 0xFFFFU;
static uint16_t s_lcdm_servo_adc_window_max;
static uint16_t s_lcdm_last_servo_adc_window = 0xFFFFU;
static uint16_t s_lcdm_servo_overshoot_adc;
static uint16_t s_lcdm_last_servo_overshoot_adc = 0xFFFFU;
static int16_t s_lcdm_last_servo_velocity = 32767;
static uint8_t s_lcdm_last_servo_event = 0xFFU;
static int8_t s_lcdm_servo_move_dir;
static int8_t s_lcdm_servo_motion_dir;
static uint8_t s_lcdm_servo_adc_lost_count;
static ServoStabilityTimer s_lcdm_servo_hold_deviation_timer;
static ServoStabilityTimer s_lcdm_servo_hold_entry_timer;
static uint8_t s_lcdm_servo_adc_jump_count;
static uint16_t s_lcdm_servo_last_motion_error = 0xFFFFU;
static uint16_t s_lcdm_servo_motion_start_error;
static ServoStabilityTimer s_lcdm_servo_motion_settle_timer;
static uint8_t s_lcdm_servo_v3_phase;
static uint16_t s_lcdm_servo_hold_anchor_adc;
static uint32_t s_lcdm_servo_customer_start_ms;
static int8_t s_lcdm_servo_customer_dir;
static uint8_t s_lcdm_servo_customer_active;
static uint8_t s_lcdm_pwm_source = LCDM_PWM_SOURCE_EXTERNAL;
static uint32_t s_lcdm_runtime_pwm_start_ms;
static uint8_t s_lcdm_runtime_pwm_seeded;
#if SERVO_ENABLE_INTERNAL_STEP_TEST
static int16_t s_lcdm_internal_target_offset_adc = 32767;
static uint16_t s_lcdm_internal_motion_anchor_adc;
static uint16_t s_lcdm_internal_last_guard_adc;
static uint32_t s_lcdm_internal_last_guard_ms;
static uint8_t s_lcdm_internal_guard_bad_count;
static uint8_t s_lcdm_internal_position_bad_count;
static uint8_t s_lcdm_internal_guard_seeded;
static uint8_t s_lcdm_internal_drive_started;
static uint8_t s_lcdm_internal_motion_locked;
static uint8_t s_lcdm_internal_active_started;
#endif
static int32_t s_lcdm_servo_pos_q4;
static int32_t s_lcdm_servo_vel_q4;
static LcdmVelocityObserver s_lcdm_velocity_observer;
static int32_t s_lcdm_servo_traj_pos_q4;
static int32_t s_lcdm_servo_traj_vel_q4;
static uint32_t s_lcdm_servo_traj_last_update_ms;
static uint16_t s_lcdm_servo_cmd_target_adc = LCDM_ADC_TEST_CENTER_RAW;
static uint8_t s_lcdm_servo_ab_seeded;


static uint16_t lcdm_param_u16(const LcdmRuntimeParam *params,
                               uint8_t index,
                               uint16_t fallback)
{
  int32_t value = params[index].value;
  if (value < 0)
  {
    return fallback;
  }
  if (value > 65535)
  {
    return fallback;
  }
  return (uint16_t)value;
}

static int32_t lcdm_param_i32(const LcdmRuntimeParam *params,
                              uint8_t index,
                              int32_t fallback)
{
  int32_t value = params[index].value;
  if ((value < params[index].min) || (value > params[index].max))
  {
    return fallback;
  }
  return value;
}

typedef struct __attribute__((packed, aligned(4)))
{
  uint32_t seq_head;
  uint32_t time_ms;
  uint16_t pwm_us;
  uint16_t pwm_raw_us;
  uint16_t pwm_period_us;
  uint16_t raw_adc;
  uint16_t target_adc;
  uint16_t feedback_adc;
  int16_t error_adc;
  int16_t duty;
  int16_t velocity_q4;
  int16_t ref_velocity;
  int16_t traj_adc;
  int16_t traj_vel_q4;
  uint16_t overshoot_adc;
  uint16_t pwm_candidate_us;
  uint8_t state;
  uint8_t event;
  uint8_t pwm_candidate_count;
  uint8_t reserved;
  uint32_t seq_tail;
} ServoCurveFrame;

/* 给 LCDM/控制嵌套调用保留栈；采集工具从 ELF 自动读取实际容量。 */
#if SERVO_R01_HIGH_RES_TRACE
/* The one-millisecond R01 PWM/ADC trace takes RAM from the event ring. */
#define SERVO_CURVE_LOG_CAPACITY 1U
#elif SERVO_DIRECTION_PROBE
/* Retain the 1536-byte minimum stack margin in the SWD-only diagnostic image. */
#define SERVO_CURVE_LOG_CAPACITY 15U
#elif SERVO_ADC_SUBSAMPLE_DIAGNOSTIC && SERVO_ENABLE_INTERNAL_STEP_TEST
/* SWD captures the live frame; keep only a short event log to fund stage aggregates. */
#define SERVO_CURVE_LOG_CAPACITY 4U
#elif SERVO_ADC_SUBSAMPLE_DIAGNOSTIC
/* Reserve RAM for raw ADC telemetry while preserving the 1536-byte stack. */
#define SERVO_CURVE_LOG_CAPACITY 7U
#elif SERVO_R04_TIMING_TRACE
/* Timing histograms need RAM; preserve the stack reserve in this diagnostic image. */
#define SERVO_CURVE_LOG_CAPACITY 6U
#elif SERVO_R01_EXPLICIT_ARM
/* The explicit-arm motion image favors stack margin; live SWD captures use the frame. */
#define SERVO_CURVE_LOG_CAPACITY 4U
#elif SERVO_ENABLE_INTERNAL_STEP_TEST
/* Keep the guarded stack reserve with the R11 elapsed-time stability state. */
#define SERVO_CURVE_LOG_CAPACITY 8U
#else
/* Keep the full LCDM build within the guarded 1536-byte stack reserve. */
#define SERVO_CURVE_LOG_CAPACITY 8U
#endif
#define SERVO_CURVE_LOG_CAPTURE_MS 900U

typedef struct __attribute__((packed, aligned(4)))
{
  uint32_t time_ms;
  uint16_t pwm_us;
  uint16_t target_adc;
  uint16_t feedback_adc;
  int16_t error_adc;
  int16_t duty;
  int16_t velocity_q4;
  uint8_t state;
  uint8_t event;
} ServoCurveLogEntry;

volatile ServoCurveFrame g_servo_curve_frame;
volatile ServoCurveLogEntry g_servo_curve_log[SERVO_CURVE_LOG_CAPACITY];
volatile uint16_t g_servo_curve_log_head;
volatile uint16_t g_servo_curve_log_count;
volatile uint32_t g_servo_curve_time_ms;
volatile uint16_t g_servo_curve_pwm_us;
volatile uint16_t g_servo_curve_pwm_raw_us;
volatile uint16_t g_servo_curve_pwm_period_us;
volatile uint16_t g_servo_curve_raw_adc;
volatile uint16_t g_servo_curve_target_adc;
volatile uint16_t g_servo_curve_feedback_adc;
volatile int16_t g_servo_curve_error_adc;
volatile int16_t g_servo_curve_duty;
volatile int16_t g_servo_curve_velocity_q4;
volatile int16_t g_servo_curve_ref_velocity;
volatile int16_t g_servo_curve_traj_adc;
volatile int16_t g_servo_curve_traj_vel_q4;
volatile uint16_t g_servo_curve_overshoot_adc;
volatile uint16_t g_servo_curve_pwm_candidate_us;
volatile uint8_t g_servo_curve_state;
volatile uint8_t g_servo_curve_event;
volatile uint8_t g_servo_curve_pwm_candidate_count;
volatile uint32_t g_servo_curve_seq_head;
volatile uint32_t g_servo_curve_seq_tail;
static uint32_t s_servo_curve_log_until_ms;
static uint32_t s_servo_curve_log_generation;
static uint8_t s_servo_curve_log_active;
static uint8_t s_servo_curve_log_force;
static uint8_t s_servo_curve_static_lock_logged;

static int16_t lcdm_clamp_i32_to_i16(int32_t value)
{
  if (value > 32767)
  {
    return 32767;
  }
  if (value < -32768)
  {
    return -32768;
  }
  return (int16_t)value;
}

static void lcdm_servo_curve_log_trigger(uint32_t now_ms)
{
  g_servo_curve_log_head = 0U;
  g_servo_curve_log_count = 0U;
  s_servo_curve_log_until_ms = now_ms + SERVO_CURVE_LOG_CAPTURE_MS;
  s_servo_curve_log_active = 1U;
  s_servo_curve_log_force = 1U;
  s_servo_curve_log_generation++;
}

static void lcdm_servo_curve_publish(uint16_t pwm_us,
                                     uint16_t raw_adc,
                                     uint16_t target_adc,
                                     uint16_t feedback_adc,
                                     int16_t error_adc,
                                     int16_t duty,
                                     uint8_t event)
{
  static uint32_t seq;
  static uint32_t last_log_ms;
  static uint32_t last_log_generation;
  static uint16_t last_log_target_adc = 0xFFFFU;
  static int16_t last_log_duty;
  static uint8_t last_log_event = 0xFFU;
  uint32_t updating_seq = seq + 1U;
  uint32_t ready_seq = seq + 2U;
  uint32_t time_ms = HAL_GetTick();
#if !SERVO_ENABLE_INTERNAL_STEP_TEST
  PWM_InputSample pwm_sample = PWM_Input_GetSample();
#endif
  int16_t velocity_q4 = lcdm_clamp_i32_to_i16(s_lcdm_servo_vel_q4);
  int8_t duty_dir = (duty > 0) ? 1 : ((duty < 0) ? -1 : 0);
  int8_t last_duty_dir = (last_log_duty > 0) ? 1 : ((last_log_duty < 0) ? -1 : 0);
  bool capture_active = (s_servo_curve_log_active != 0U);
  bool log_now;

  if ((last_log_generation != s_servo_curve_log_generation) || (s_servo_curve_log_force != 0U))
  {
    last_log_ms = 0U;
    last_log_target_adc = 0xFFFFU;
    last_log_duty = 0;
    last_log_event = 0xFFU;
    last_log_generation = s_servo_curve_log_generation;
  }
  if (capture_active && ((int32_t)(time_ms - s_servo_curve_log_until_ms) > 0))
  {
    s_servo_curve_log_active = 0U;
    capture_active = false;
  }

  log_now = (s_servo_curve_log_force != 0U) ||
                 ((uint32_t)(time_ms - last_log_ms) >= 20U) ||
                 (target_adc != last_log_target_adc) ||
                 (duty_dir != last_duty_dir) ||
                 (((duty < 0) ? -duty : duty) >=
                  (int16_t)(((last_log_duty < 0) ? -last_log_duty : last_log_duty) + 160)) ||
                 (((last_log_duty < 0) ? -last_log_duty : last_log_duty) >=
                  (int16_t)(((duty < 0) ? -duty : duty) + 160)) ||
                 (event != last_log_event);

  g_servo_curve_frame.seq_head = updating_seq;
  g_servo_curve_frame.seq_tail = updating_seq;
  g_servo_curve_frame.time_ms = time_ms;
  g_servo_curve_frame.pwm_us = pwm_us;
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  g_servo_curve_frame.pwm_raw_us = pwm_us;
  g_servo_curve_frame.pwm_period_us = 20000U;
  g_servo_curve_frame.pwm_candidate_us = pwm_us;
  g_servo_curve_frame.pwm_candidate_count = 0U;
#else
  g_servo_curve_frame.pwm_raw_us = pwm_sample.raw_pulse_us;
  g_servo_curve_frame.pwm_period_us = (uint16_t)pwm_sample.period_us;
  g_servo_curve_frame.pwm_candidate_us = pwm_sample.candidate_pulse_us;
  g_servo_curve_frame.pwm_candidate_count = pwm_sample.candidate_count;
#endif
  g_servo_curve_frame.raw_adc = raw_adc;
  g_servo_curve_frame.target_adc = target_adc;
  g_servo_curve_frame.feedback_adc = feedback_adc;
  g_servo_curve_frame.error_adc = error_adc;
  g_servo_curve_frame.duty = duty;
  g_servo_curve_frame.velocity_q4 = velocity_q4;
  g_servo_curve_frame.state = s_lcdm_servo_current_state;
  g_servo_curve_frame.event = event;
  g_servo_curve_frame.seq_tail = ready_seq;
  g_servo_curve_frame.seq_head = ready_seq;
  seq = ready_seq;

  if (capture_active && log_now)
  {
    uint16_t head = g_servo_curve_log_head;
    volatile ServoCurveLogEntry *entry = &g_servo_curve_log[head];
    entry->time_ms = time_ms;
    entry->pwm_us = pwm_us;
    entry->target_adc = target_adc;
    entry->feedback_adc = feedback_adc;
    entry->error_adc = error_adc;
    entry->duty = duty;
    entry->velocity_q4 = velocity_q4;
    entry->state = s_lcdm_servo_current_state;
    entry->event = event;
    head++;
    if (head >= SERVO_CURVE_LOG_CAPACITY)
    {
      head = 0U;
    }
    g_servo_curve_log_head = head;
    if (g_servo_curve_log_count < SERVO_CURVE_LOG_CAPACITY)
    {
      g_servo_curve_log_count++;
    }
    last_log_ms = time_ms;
    last_log_target_adc = target_adc;
    last_log_duty = duty;
    last_log_event = event;
    s_servo_curve_log_force = 0U;
  }
}

static void lcdm_fill(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
  char cmd[48];
  (void)lcdm_snprintf(cmd, sizeof(cmd), "fill %u,%u,%u,%u,%u", x, y, w, h, color);
  pa7_tjc_write_cmd(cmd);
}

static void lcdm_text(uint16_t x,
                      uint16_t y,
                      uint16_t w,
                      uint16_t h,
                      uint16_t color,
                      uint16_t bg,
                      uint8_t align,
                      const char *text)
{
  /* 本页文本最长 32 字节；避免大命令缓冲叠加控制循环压穿参数 RAM。 */
  char cmd[160];
  (void)lcdm_snprintf(cmd,
                 sizeof(cmd),
                 "xstr %u,%u,%u,%u,%u,%u,%u,%u,1,1,\"%s\"",
                 x,
                 y,
                 w,
                 h,
                 LCDM_TJC_FONT_ID,
                 color,
                 bg,
                 align,
                 text);
  pa7_tjc_write_cmd(cmd);
}

static void lcdm_button(uint16_t x, uint16_t w, const char *text, uint16_t bg)
{
  lcdm_fill(x, LCDM_FOOTER_Y, w, LCDM_FOOTER_H, bg);
  lcdm_text((uint16_t)(x + 2U), (uint16_t)(LCDM_FOOTER_Y + 5U), (uint16_t)(w - 4U), 22U, LCDM_COLOR_WHITE, bg, 1U, text);
}

static void lcdm_footer(const char *left, const char *mid, const char *right)
{
  lcdm_button(0U, LCDM_FOOTER_SEG_W, left, LCDM_COLOR_DARK_GRAY);
  lcdm_button(LCDM_FOOTER_SEG_W, LCDM_FOOTER_SEG_W, mid, LCDM_COLOR_NAVY);
  lcdm_button((uint16_t)(LCDM_FOOTER_SEG_W * 2U), LCDM_FOOTER_SEG_W, right, LCDM_COLOR_DARK_GRAY);
}

static void lcdm_page_batch_begin(void)
{
  pa7_tjc_write_cmd("ref_stop");
}

static void lcdm_page_batch_end(void)
{
  pa7_tjc_write_cmd("ref_star");
  pa7_tjc_write_cmd("ref_stop");
}

static void lcdm_page_base(const char *title, const char *status)
{
  pa7_tjc_write_cmd("cls 65535");
#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
  lcdm_runtime_wait_ms_with_control(LCDM_TJC_PAGE_CLEAR_MS);
#else
  wait_systick_ticks((SystemCoreClock / 1000U) * LCDM_TJC_PAGE_CLEAR_MS);
#endif
  lcdm_fill(0U, 0U, LCDM_W, LCDM_TITLE_H, LCDM_COLOR_NAVY);
  lcdm_text(6U, 3U, 340U, 26U, LCDM_COLOR_WHITE, LCDM_COLOR_NAVY, 0U, title);
  lcdm_text(350U, 3U, 124U, 26U, LCDM_COLOR_WHITE, LCDM_COLOR_NAVY, 2U, status);
}

static const char *lcdm_input_mode_text(void)
{
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  return (g_lcdm_motion_phase_use_internal_pwm != 0U) ? "INTPWM" : "EXTPWM";
#elif SERVO_ENABLE_INTERNAL_STEP_TEST
  return "STEP";
#else
  return (s_lcdm_pwm_source == LCDM_PWM_SOURCE_EXTERNAL) ? "EXTPWM" : "INTPWM";
#endif
}

static uint16_t lcdm_row_bg(uint8_t row)
{
  return (row & 1U) ? LCDM_COLOR_WHITE : LCDM_COLOR_ROW_ALT;
}

static void lcdm_row_ex(uint8_t row, const char *name, const char *value, uint16_t value_color, bool selected)
{
  uint16_t y = (uint16_t)(LCDM_ROW_Y + ((uint16_t)row * LCDM_ROW_STEP));
  uint16_t bg = lcdm_row_bg(row);
  uint16_t name_color = selected ? LCDM_COLOR_RED : LCDM_COLOR_BLUE;

  lcdm_fill(LCDM_ROW_BG_X, (uint16_t)(y - 2U), LCDM_ROW_W, (uint16_t)(LCDM_ROW_H + 2U), bg);
  lcdm_text(LCDM_ROW_X, y, LCDM_ROW_NAME_W, LCDM_ROW_H, name_color, bg, 0U, name);
  lcdm_text(LCDM_ROW_VALUE_X, y, LCDM_ROW_VALUE_W, LCDM_ROW_H, value_color, bg, 0U, value);
}

static void lcdm_row(uint8_t row, const char *name, const char *value, uint16_t value_color)
{
  lcdm_row_ex(row, name, value, value_color, false);
}

static void lcdm_value_cell(uint8_t row, const char *value, uint16_t value_color)
{
  uint16_t y = (uint16_t)(LCDM_ROW_Y + ((uint16_t)row * LCDM_ROW_STEP));
  uint16_t bg = lcdm_row_bg(row);

  lcdm_text(LCDM_ROW_VALUE_X, y, LCDM_ROW_VALUE_W, LCDM_ROW_H, value_color, bg, 0U, value);
}

static void lcdm_menu_row_ex(uint8_t row, const char *text, bool pressed)
{
  uint8_t grid_row = (uint8_t)(row % LCDM_MENU_ROWS);
  uint8_t grid_col = (uint8_t)(row / LCDM_MENU_ROWS);
  uint16_t x = (uint16_t)(LCDM_MENU_GRID_X + ((uint16_t)grid_col * LCDM_MENU_COL_STEP));
  uint16_t y = (uint16_t)(LCDM_MENU_GRID_Y + ((uint16_t)grid_row * LCDM_MENU_ROW_STEP));
  uint16_t bg = lcdm_row_bg(grid_row);
  uint16_t fg = pressed ? LCDM_COLOR_RED : LCDM_COLOR_BLACK;

  lcdm_text((uint16_t)(x + 8U),
            (uint16_t)(y + 4U),
            (uint16_t)(LCDM_MENU_CELL_W - 16U),
            28U,
            fg,
            bg,
            1U,
            text);
}

static void lcdm_menu_grid_background(void)
{
  for (uint8_t row = 0U; row < LCDM_MENU_ROWS; row++)
  {
    uint16_t y = (uint16_t)(LCDM_MENU_GRID_Y + ((uint16_t)row * LCDM_MENU_ROW_STEP));
    lcdm_fill(LCDM_ROW_BG_X, (uint16_t)(y - 2U), LCDM_ROW_W, (uint16_t)(LCDM_MENU_CELL_H + 2U), lcdm_row_bg(row));
  }
}

static void lcdm_menu_row(uint8_t row, const char *text)
{
  lcdm_menu_row_ex(row, text, false);
}

static void lcdm_param_row(uint8_t row, const LcdmRuntimeParam *param, bool selected)
{
  char text[36];

  if ((param->unit != NULL) && (param->unit[0] != '\0'))
  {
    (void)lcdm_snprintf(text, sizeof(text), "%ld %s", (long)param->value, param->unit);
  }
  else
  {
    (void)lcdm_snprintf(text, sizeof(text), "%ld", (long)param->value);
  }

  lcdm_row_ex(row, param->name, text, selected ? LCDM_COLOR_RED : LCDM_COLOR_BLUE, selected);
}

static void lcdm_adjust_param(LcdmRuntimeParam *params, uint8_t count, uint8_t selected, int8_t direction)
{
  int32_t value;

  if (selected >= count)
  {
    return;
  }

  value = params[selected].value + ((int32_t)direction * params[selected].step);
  if (value < params[selected].min)
  {
    value = params[selected].min;
  }
  else if (value > params[selected].max)
  {
    value = params[selected].max;
  }
  params[selected].value = value;
}

static void lcdm_draw_param_page(const char *title,
                                 const char *status,
                                 LcdmRuntimeParam *params,
                                 uint8_t count,
                                 uint8_t selected)
{
  lcdm_page_base(title, status);
  for (uint8_t i = 0U; (i < count) && (i < LCDM_VISIBLE_ROWS); i++)
  {
    lcdm_param_row(i, &params[i], i == selected);
  }
  lcdm_footer("-", "BK", "+");
}

static void lcdm_draw_p01(void)
{
  lcdm_page_base("P01", "SEL");
  lcdm_menu_grid_background();
  for (uint8_t i = 0U; (i < LCDM_ARRAY_COUNT(s_lcdm_menu_text)) && (i < LCDM_MENU_VISIBLE_COUNT); i++)
  {
    lcdm_menu_row(i, s_lcdm_menu_text[i]);
  }
  lcdm_footer("MN", "BK", "ENT");
}

static bool lcdm_pwm_sample_is_fresh(const PWM_InputSample *sample)
{
  const ServoParams *params = Servo_Params_Get();

  return sample->valid &&
         ((uint32_t)(HAL_GetTick() - sample->last_edge_ms) <= params->input_timeout_ms);
}

static bool lcdm_pwm_runtime_internal_enabled(void)
{
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  if (g_lcdm_motion_phase_use_internal_pwm != 0U)
  {
    return true;
  }
#endif
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  return true;
#else
  return (s_lcdm_pwm_source != LCDM_PWM_SOURCE_EXTERNAL);
#endif
}

static void lcdm_runtime_pwm_test_sample(PWM_InputSample *sample)
{
  uint32_t now = HAL_GetTick();
  uint32_t elapsed;
  uint32_t phase;
  uint16_t pulse;
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  static uint16_t s_runtime_last_pulse = 0xFFFFU;
  static uint8_t s_runtime_last_valid = 0xFFU;
  static uint32_t s_runtime_pulse_count;
#endif

  if (s_lcdm_runtime_pwm_seeded == 0U)
  {
    s_lcdm_runtime_pwm_start_ms = now;
    s_lcdm_runtime_pwm_seeded = 1U;
  }

#if SERVO_R01_EXPLICIT_ARM && !SERVO_HBRIDGE_FORCE_COAST
  if ((s_lcdm_internal_active_started == 0U) &&
      (g_r01_active_test_arm_request == 0x52303141UL))
  {
    g_r01_active_test_arm_request = 1U;
    s_lcdm_runtime_pwm_start_ms = now - 30000UL;
    s_lcdm_runtime_pwm_seeded = 1U;
  }
  if ((s_lcdm_internal_active_started == 0U) &&
      (g_r01_active_test_arm_request != 1U))
  {
    g_r01_active_test_arm_request = 0U;
    pulse = LCDM_SERVO_INTERNAL_TEST_CENTER_US;
    goto publish_internal_test_sample;
  }
#endif

  elapsed = now - s_lcdm_runtime_pwm_start_ms;
#if SERVO_ENABLE_INTERNAL_STEP_TEST
#if SERVO_R04_TIMING_TRACE
  if (s_r04_sweep_started == 0U)
  {
    if (g_r04_sweep_start_request == 0U)
    {
      pulse = LCDM_SERVO_INTERNAL_TEST_CENTER_US;
      goto publish_internal_test_sample;
    }
    s_lcdm_runtime_pwm_start_ms = now;
    s_lcdm_runtime_pwm_seeded = 1U;
    g_r04_sweep_start_request = 0U;
    s_r04_sweep_started = 1U;
#if SERVO_R04_TIMING_TRACE
    lcdm_r04_reset_window();
#endif
    elapsed = 0U;
  }
#endif
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC && !SERVO_R01_PRODUCTION_LOOP_TEST
  if (s_adc_diag_sweep_started == 0U)
  {
    if (g_adc_diag_start_request != 0U)
    {
      s_lcdm_runtime_pwm_start_ms = now;
      s_lcdm_runtime_pwm_seeded = 1U;
      s_adc_diag_sweep_started = 1U;
      g_adc_diag_start_request = 0U;
      for (uint32_t stage = 0U; stage < 4U; stage++)
      {
        for (uint32_t field = 0U; field < 8U; field++)
        {
          g_r01_stage_stats[stage][field] =
            ((field == 1U) || (field == 3U) || (field == 5U)) ? 0xFFFFU : 0U;
        }
      }
      elapsed = 0U;
    }
    else
    {
      pulse = LCDM_SERVO_INTERNAL_TEST_CENTER_US;
      goto publish_internal_test_sample;
    }
  }
#endif
  /* Center-only diagnostic: hold each step for one second for clean feedback statistics. */
  /* Give the SWD observer time to attach after the under-reset download. */
  const uint32_t baseline_ms = 30000U;
  const uint32_t step_ms = 1000U;
  if (elapsed < baseline_ms)
  {
    pulse = LCDM_SERVO_INTERNAL_TEST_CENTER_US;
  }
  else if (elapsed < LCDM_SERVO_R01_STEP_END_MS)
  {
#if SERVO_R01_EXPLICIT_ARM
    static const uint16_t steps[2] = {LCDM_SERVO_INTERNAL_TEST_CENTER_US + SERVO_R01_TEST_STEP_US,
                                      LCDM_SERVO_INTERNAL_TEST_CENTER_US};
    uint32_t step_index = ((elapsed - baseline_ms) / step_ms) % 2U;
    pulse = steps[step_index];
#else
    static const uint16_t steps[6] = {1504U, 1505U, 1506U, 1505U, 1504U, 1503U};
    pulse = steps[(elapsed - baseline_ms) / step_ms];
#endif
  }
  else
  {
    pulse = LCDM_SERVO_INTERNAL_TEST_CENTER_US;
  }
#else
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  phase = (elapsed / 4000UL) % 2UL;
#if SERVO_LCDM_MOTION_PHASE_DIRECTION
  pulse = (phase == 0UL) ? SERVO_LCDM_MOTION_PHASE_BASE_PULSE_US :
      (uint16_t)(SERVO_LCDM_MOTION_PHASE_BASE_PULSE_US - SERVO_LCDM_MOTION_PHASE_STEP_US);
#else
  pulse = (phase == 0UL) ? SERVO_LCDM_MOTION_PHASE_BASE_PULSE_US :
      (uint16_t)(SERVO_LCDM_MOTION_PHASE_BASE_PULSE_US + SERVO_LCDM_MOTION_PHASE_STEP_US);
#endif
#else
  phase = (elapsed / 4000UL) % 2UL;
  pulse = (phase == 0UL) ? 1000U : 2000U;
#endif
#endif

publish_internal_test_sample:
  sample->pulse_us = pulse;
  sample->raw_pulse_us = pulse;
  sample->candidate_pulse_us = pulse;
  sample->candidate_count = 0U;
  sample->period_us = 20000UL;
  sample->last_edge_ms = now;
  sample->edge_count = now;
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  sample->raw_high = false;
  sample->valid = true;
  if ((pulse != s_runtime_last_pulse) ||
      (sample->valid != (s_runtime_last_valid != 0U)))
  {
    s_runtime_last_pulse = pulse;
    s_runtime_last_valid = sample->valid ? 1U : 0U;
    s_runtime_pulse_count++;
  }
  sample->pulse_count = s_runtime_pulse_count;
#else
  sample->pulse_count = now / 20UL;
  sample->raw_high = false;
  sample->valid = true;
#endif
}

#if SERVO_ENABLE_INTERNAL_STEP_TEST
static void lcdm_internal_step_test_sample(PWM_InputSample *sample)
{
  lcdm_runtime_pwm_test_sample(sample);
}
#endif

static void lcdm_reset_pwm_live_cache(void)
{
  s_lcdm_last_pwm_pulse_us = 0xFFFFU;
  s_lcdm_last_pwm_control_us = 0xFFFFU;
  s_lcdm_last_pwm_period_us = 0xFFFFFFFFUL;
  s_lcdm_last_servo_target_adc = 0xFFFFU;
  s_lcdm_last_servo_target_mv = 0xFFFFU;
  s_lcdm_last_servo_feedback_adc = 0xFFFFU;
  s_lcdm_last_servo_error_adc = 32767;
  s_lcdm_last_pwm_duty = 32767;
  s_lcdm_last_pwm_direction = 127;
  s_lcdm_last_pwm_state = 0xFFU;
#if SERVO_R01_EXPLICIT_ARM
  s_lcdm_last_r01_display_stage = 0xFFU;
  s_lcdm_last_r01_display_duty = 32767;
#endif
  s_lcdm_servo_current_duty = 0;
  s_lcdm_servo_slew_tick_ms = HAL_GetTick();
  s_lcdm_servo_output_dir = 0;
  s_lcdm_servo_reverse_dead_until_ms = 0U;
  s_lcdm_servo_reverse_dead_active = 0U;
  s_lcdm_servo_current_velocity = 0;
  s_lcdm_servo_ref_velocity = 0;
  s_lcdm_servo_current_state = LCDM_SERVO_STATE_NO_PWM;
  s_lcdm_servo_current_range = LCDM_PWM_RANGE_IN;
  s_lcdm_servo_prev_feedback_adc = 0xFFFFU;
  s_lcdm_servo_prev_target_adc = 0xFFFFU;
  s_lcdm_servo_dir_bad_count = 0U;
  s_lcdm_servo_dir_alarm = 0U;
  s_lcdm_servo_prev_motor_invert = s_lcdm_driver_params[0].value;
  s_lcdm_servo_filtered_feedback_adc = 0U;
  s_lcdm_servo_last_control_feedback_adc = 0U;
  s_lcdm_servo_last_target_adc = 0xFFFFU;
  s_lcdm_servo_last_control_pulse_us = 0xFFFFU;
  s_lcdm_servo_velocity_feedback_adc = 0xFFFFU;
  s_lcdm_servo_latched_pulse_us = LCDM_SERVO_INPUT_MID_US;
  s_lcdm_servo_candidate_pulse_us = LCDM_SERVO_INPUT_MID_US;
  s_lcdm_servo_last_processed_pulse_count = 0UL;
  s_lcdm_servo_latched_pulse_seeded = 0U;
  s_lcdm_servo_candidate_count = 0U;
  s_lcdm_servo_filter_seeded = 0U;
  s_lcdm_servo_hold_active = 0U;
  s_lcdm_servo_cmd_sensitive = 0U;
  s_lcdm_last_servo_pwm_window = 0xFFFFU;
  s_lcdm_servo_adc_window_min = 0xFFFFU;
  s_lcdm_servo_adc_window_max = 0U;
  s_lcdm_last_servo_adc_window = 0xFFFFU;
  s_lcdm_servo_overshoot_adc = 0U;
  s_lcdm_last_servo_overshoot_adc = 0xFFFFU;
  s_lcdm_last_servo_velocity = 32767;
  s_lcdm_last_servo_event = 0xFFU;
  s_lcdm_servo_move_dir = 0;
  s_lcdm_servo_motion_dir = 0;
  s_lcdm_servo_adc_lost_count = 0U;
  ServoStabilityTimer_Reset(&s_lcdm_servo_hold_deviation_timer);
  ServoStabilityTimer_Reset(&s_lcdm_servo_hold_entry_timer);
  s_lcdm_servo_adc_jump_count = 0U;
  s_lcdm_servo_last_motion_error = 0xFFFFU;
  s_lcdm_servo_motion_start_error = 0U;
  ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
  s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_IDLE;
  lcdm_servo_customer_profile_clear(0U);
  s_lcdm_servo_hold_anchor_adc = LCDM_ADC_TEST_CENTER_RAW;
  s_lcdm_servo_pos_q4 = 0;
  s_lcdm_servo_vel_q4 = 0;
  memset(&s_lcdm_velocity_observer, 0, sizeof(s_lcdm_velocity_observer));
  s_lcdm_servo_traj_pos_q4 = 0;
  s_lcdm_servo_traj_vel_q4 = 0;
  s_lcdm_servo_traj_last_update_ms = HAL_GetTick();
  s_lcdm_servo_cmd_target_adc = LCDM_ADC_TEST_CENTER_RAW;
  s_lcdm_servo_ab_seeded = 0U;
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  s_lcdm_internal_target_offset_adc = 32767;
  s_lcdm_internal_motion_anchor_adc = 0U;
  s_lcdm_internal_last_guard_adc = 0U;
  s_lcdm_internal_last_guard_ms = 0U;
  s_lcdm_internal_guard_bad_count = 0U;
  s_lcdm_internal_position_bad_count = 0U;
  s_lcdm_internal_guard_seeded = 0U;
  s_lcdm_internal_drive_started = 0U;
  s_lcdm_internal_motion_locked = 0U;
#if SERVO_R01_EXPLICIT_ARM && !SERVO_HBRIDGE_FORCE_COAST
  g_r01_active_test_arm_request = 0U;
#endif
  g_r01_diag_lock_reason = 0U;
  g_r01_diag_lock_feedback = 0U;
  g_r01_diag_lock_error = 0;
  g_r01_diag_lock_displacement = 0;
  s_lcdm_internal_active_started = 0U;
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC
  g_adc_diag_start_request = 0U;
  s_adc_diag_sweep_started = 0U;
#endif
#endif
  s_lcdm_runtime_pwm_start_ms = HAL_GetTick();
  s_lcdm_runtime_pwm_seeded = 0U;
}

static uint16_t lcdm_clamp_u16(uint32_t value, uint16_t min_value, uint16_t max_value)
{
  if (value < min_value)
  {
    return min_value;
  }
  if (value > max_value)
  {
    return max_value;
  }
  return (uint16_t)value;
}

static uint16_t lcdm_mv_to_adc(uint16_t mv, uint16_t vdd_mv)
{
  if (vdd_mv == 0U)
  {
    vdd_mv = 3300U;
  }
  return lcdm_clamp_u16(((((uint32_t)mv * 4095U) + (vdd_mv / 2U)) / vdd_mv), 0U, 4095U);
}

static LcdmPwmRangeState lcdm_pwm_range_state(uint16_t pulse_us)
{
  uint16_t low_us = (uint16_t)s_lcdm_cal_params[3].value;
  uint16_t high_us = (uint16_t)s_lcdm_cal_params[4].value;

  if (low_us >= LCDM_SERVO_INPUT_MID_US)
  {
    low_us = 600U;
  }
  if (high_us <= LCDM_SERVO_INPUT_MID_US)
  {
    high_us = 2400U;
  }

  if (pulse_us < low_us)
  {
    return LCDM_PWM_RANGE_LOW;
  }
  if (pulse_us > high_us)
  {
    return LCDM_PWM_RANGE_HIGH;
  }
  return LCDM_PWM_RANGE_IN;
}

static uint16_t lcdm_servo_update_latched_pulse(uint16_t pulse_us, uint32_t pulse_count)
{
  uint16_t stable_band = (uint16_t)s_lcdm_startup_params[LCDM_STARTUP_PARAM_INPUT_STABLE_BAND].value;
  uint16_t delta;

  if (stable_band > 50U)
  {
    stable_band = 50U;
  }

  if (s_lcdm_servo_latched_pulse_seeded == 0U)
  {
    s_lcdm_servo_latched_pulse_us = pulse_us;
    s_lcdm_servo_candidate_pulse_us = pulse_us;
    s_lcdm_servo_last_processed_pulse_count = pulse_count;
    s_lcdm_servo_latched_pulse_seeded = 1U;
    s_lcdm_servo_candidate_count = 0U;
    return s_lcdm_servo_latched_pulse_us;
  }

  if (pulse_count == s_lcdm_servo_last_processed_pulse_count)
  {
    return s_lcdm_servo_latched_pulse_us;
  }
  s_lcdm_servo_last_processed_pulse_count = pulse_count;

  if (lcdm_pwm_range_state(pulse_us) != LCDM_PWM_RANGE_IN)
  {
    s_lcdm_servo_latched_pulse_us = pulse_us;
    s_lcdm_servo_candidate_pulse_us = pulse_us;
    s_lcdm_servo_candidate_count = 0U;
    return s_lcdm_servo_latched_pulse_us;
  }

  delta = (pulse_us > s_lcdm_servo_latched_pulse_us) ?
          (uint16_t)(pulse_us - s_lcdm_servo_latched_pulse_us) :
          (uint16_t)(s_lcdm_servo_latched_pulse_us - pulse_us);
  if (delta > stable_band)
  {
    s_lcdm_servo_latched_pulse_us = pulse_us;
    s_lcdm_servo_candidate_pulse_us = pulse_us;
    s_lcdm_servo_candidate_count = 0U;
  }
  else
  {
    s_lcdm_servo_candidate_pulse_us = s_lcdm_servo_latched_pulse_us;
    s_lcdm_servo_candidate_count = 0U;
  }

  return s_lcdm_servo_latched_pulse_us;
}

static uint16_t lcdm_pwm_to_target_mv(uint16_t pulse_us)
{
  uint16_t low_mv = (uint16_t)s_lcdm_cal_params[0].value;
  uint16_t mid_mv = (uint16_t)s_lcdm_cal_params[1].value;
  uint16_t high_mv = (uint16_t)s_lcdm_cal_params[2].value;
  uint16_t low_us = (uint16_t)s_lcdm_cal_params[3].value;
  uint16_t high_us = (uint16_t)s_lcdm_cal_params[4].value;
  uint16_t mid_us = LCDM_SERVO_INPUT_MID_US;
  uint32_t numerator;
  uint32_t denominator;

  if (low_us >= mid_us)
  {
    low_us = 600U;
  }
  if (high_us <= mid_us)
  {
    high_us = 2400U;
  }
  if (mid_mv < low_mv)
  {
    mid_mv = low_mv;
  }
  if (high_mv < mid_mv)
  {
    high_mv = mid_mv;
  }

  if (pulse_us <= low_us)
  {
    return low_mv;
  }
  if (pulse_us >= high_us)
  {
    return high_mv;
  }
  if (pulse_us <= mid_us)
  {
    numerator = (uint32_t)(pulse_us - low_us) * (uint32_t)(mid_mv - low_mv);
    denominator = (uint32_t)(mid_us - low_us);
    return (uint16_t)(low_mv + ((numerator + (denominator / 2U)) / denominator));
  }

  numerator = (uint32_t)(pulse_us - mid_us) * (uint32_t)(high_mv - mid_mv);
  denominator = (uint32_t)(high_us - mid_us);
  return (uint16_t)(mid_mv + ((numerator + (denominator / 2U)) / denominator));
}

static uint16_t lcdm_pwm_to_target_adc(uint16_t pulse_us)
{
  uint16_t target_mv = lcdm_pwm_to_target_mv(pulse_us);
  return lcdm_mv_to_adc(target_mv, LCDM_SERVO_TARGET_ADC_VDD_MV);
}

static void lcdm_servo_adc_window_add(uint16_t raw_adc)
{
  if (raw_adc < s_lcdm_servo_adc_window_min)
  {
    s_lcdm_servo_adc_window_min = raw_adc;
  }
  if (raw_adc > s_lcdm_servo_adc_window_max)
  {
    s_lcdm_servo_adc_window_max = raw_adc;
  }
}

static uint16_t lcdm_servo_adc_window_take(void)
{
  uint16_t window = 0U;
  if ((s_lcdm_servo_adc_window_min != 0xFFFFU) &&
      (s_lcdm_servo_adc_window_max >= s_lcdm_servo_adc_window_min))
  {
    window = (uint16_t)(s_lcdm_servo_adc_window_max - s_lcdm_servo_adc_window_min);
  }
  s_lcdm_servo_adc_window_min = 0xFFFFU;
  s_lcdm_servo_adc_window_max = 0U;
  return window;
}

static bool lcdm_servo_adc_is_valid(uint16_t raw_adc)
{
  return ((raw_adc > LCDM_SERVO_ADC_LOST_LOW_COUNT) &&
          (raw_adc < LCDM_SERVO_ADC_LOST_HIGH_COUNT));
}

static bool lcdm_servo_reverse_alarm_update(uint16_t target_adc,
                                            uint16_t feedback_adc,
                                            int16_t error_adc,
                                            int16_t duty)
{
  int16_t feedback_delta;
  uint16_t abs_error = (error_adc < 0) ? (uint16_t)(-error_adc) : (uint16_t)error_adc;
  uint16_t abs_duty = (duty < 0) ? (uint16_t)(-duty) : (uint16_t)duty;
  uint16_t target_delta;
  bool moving_away = false;
  int32_t motor_invert = s_lcdm_driver_params[0].value;

  if (motor_invert != s_lcdm_servo_prev_motor_invert)
  {
    s_lcdm_servo_dir_bad_count = 0U;
    s_lcdm_servo_dir_alarm = 0U;
    s_lcdm_servo_prev_feedback_adc = feedback_adc;
    s_lcdm_servo_prev_target_adc = target_adc;
    s_lcdm_servo_prev_motor_invert = motor_invert;
    return false;
  }

  if (s_lcdm_driver_params[1].value == 0)
  {
    s_lcdm_servo_dir_bad_count = 0U;
    s_lcdm_servo_dir_alarm = 0U;
    s_lcdm_servo_prev_feedback_adc = feedback_adc;
    s_lcdm_servo_prev_target_adc = target_adc;
    return false;
  }

  target_delta = (target_adc > s_lcdm_servo_prev_target_adc) ?
                 (uint16_t)(target_adc - s_lcdm_servo_prev_target_adc) :
                 (uint16_t)(s_lcdm_servo_prev_target_adc - target_adc);
  if ((s_lcdm_servo_prev_target_adc != 0xFFFFU) &&
      (target_delta > LCDM_SERVO_DIR_CHECK_MIN_ERROR))
  {
    s_lcdm_servo_dir_bad_count = 0U;
    s_lcdm_servo_dir_alarm = 0U;
  }

  if (s_lcdm_servo_prev_feedback_adc == 0xFFFFU)
  {
    s_lcdm_servo_prev_feedback_adc = feedback_adc;
    s_lcdm_servo_prev_target_adc = target_adc;
    return false;
  }

  feedback_delta = (int16_t)((int32_t)feedback_adc - (int32_t)s_lcdm_servo_prev_feedback_adc);
  s_lcdm_servo_prev_feedback_adc = feedback_adc;
  s_lcdm_servo_prev_target_adc = target_adc;

  if ((abs_error < LCDM_SERVO_DIR_CHECK_MIN_ERROR) || (abs_duty < LCDM_SERVO_DIR_CHECK_MIN_DUTY))
  {
    if (s_lcdm_servo_dir_bad_count > 0U)
    {
      s_lcdm_servo_dir_bad_count--;
    }
    return (s_lcdm_servo_dir_alarm != 0U);
  }

  if ((error_adc > 0) && (feedback_delta < 0))
  {
    moving_away = true;
    feedback_delta = (int16_t)-feedback_delta;
  }
  else if ((error_adc < 0) && (feedback_delta > 0))
  {
    moving_away = true;
  }

  if (moving_away && ((uint16_t)feedback_delta >= LCDM_SERVO_DIR_CHECK_MIN_STEP) &&
      ((uint16_t)feedback_delta <= LCDM_SERVO_DIR_CHECK_MAX_STEP))
  {
    if (s_lcdm_servo_dir_bad_count < LCDM_SERVO_DIR_CHECK_TRIP_COUNT)
    {
      s_lcdm_servo_dir_bad_count++;
    }
    if (s_lcdm_servo_dir_bad_count >= LCDM_SERVO_DIR_CHECK_TRIP_COUNT)
    {
      s_lcdm_servo_dir_alarm = 1U;
    }
  }
  else if (moving_away)
  {
    s_lcdm_servo_dir_bad_count = 0U;
  }
  else if (feedback_delta != 0)
  {
    s_lcdm_servo_dir_bad_count = 0U;
  }

  return (s_lcdm_servo_dir_alarm != 0U);
}

static int8_t lcdm_servo_duty_dir(int16_t duty)
{
  if (duty > 0)
  {
    return 1;
  }
  if (duty < 0)
  {
    return -1;
  }
  return 0;
}

static void lcdm_servo_clear_output_guard(void)
{
  s_lcdm_servo_output_dir = 0;
  s_lcdm_servo_reverse_dead_until_ms = 0U;
  s_lcdm_servo_reverse_dead_active = 0U;
}

static void __attribute__((noinline)) lcdm_servo_customer_profile_clear(uint8_t reason)
{
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  if (s_lcdm_servo_customer_active != 0U)
  {
    uint32_t elapsed = HAL_GetTick() - s_lcdm_servo_customer_start_ms;
    g_lcdm_motion_phase_exit_reason = reason;
    g_lcdm_motion_phase_exit_phase = (uint8_t)s_lcdm_motion_phase;
    g_lcdm_motion_phase_exit_state = s_lcdm_servo_current_state;
    g_lcdm_motion_phase_exit_elapsed_ms =
        (elapsed > UINT16_MAX) ? UINT16_MAX : (uint16_t)elapsed;
    g_lcdm_motion_phase_exit_feedback_adc = s_lcdm_servo_filtered_feedback_adc;
    g_lcdm_motion_phase_exit_hbridge_duty = HBridge_GetDuty();
    if (g_lcdm_motion_phase_exit_count < UINT16_MAX)
    {
      g_lcdm_motion_phase_exit_count++;
    }
    g_lcdm_motion_phase_requested_duty = 0;
    g_lcdm_motion_phase_final_duty = 0;
  }
#else
  (void)reason;
#endif
  s_lcdm_servo_customer_active = 0U;
  s_lcdm_servo_customer_dir = 0;
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  s_lcdm_motion_phase = LCDM_MOTION_PHASE_COAST;
#endif
}

static void lcdm_servo_enter_hold(uint16_t control_pulse_us,
                                  uint16_t raw_adc,
                                  uint16_t target_adc,
                                  uint16_t feedback_adc,
                                  int16_t error_adc,
                                  uint8_t event)
{
  HBridge_Brake();
  s_lcdm_servo_traj_pos_q4 = (int32_t)target_adc << 4;
  s_lcdm_servo_traj_vel_q4 = 0;
  s_lcdm_servo_traj_last_update_ms = HAL_GetTick();
  s_lcdm_servo_ref_velocity = 0;
  s_lcdm_servo_current_duty = 0;
  lcdm_servo_clear_output_guard();
  s_lcdm_servo_current_state = LCDM_SERVO_STATE_HOLD;
  s_lcdm_servo_hold_active = 1U;
  s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_HOLD;
  s_lcdm_servo_hold_anchor_adc = target_adc;
  ServoStabilityTimer_Reset(&s_lcdm_servo_hold_deviation_timer);
  s_lcdm_servo_move_dir = 0;
  s_lcdm_servo_motion_dir = 0;
  s_lcdm_servo_last_motion_error = 0xFFFFU;
  ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
  lcdm_servo_customer_profile_clear(0U);
  s_lcdm_servo_last_control_feedback_adc = feedback_adc;
  lcdm_servo_curve_publish(control_pulse_us, raw_adc, target_adc, feedback_adc, error_adc, 0, event);
}

static int16_t __attribute__((noinline)) lcdm_servo_stop_publish(uint16_t control_pulse_us,
                                                                 uint16_t raw_adc,
                                                                 uint16_t target_adc,
                                                                 uint16_t feedback_adc,
                                                                 int16_t error_adc,
                                                                 uint8_t state,
                                                                 uint8_t event,
                                                                 bool brake)
{
  if (brake)
  {
    HBridge_Brake();
  }
  else
  {
    HBridge_Coast();
  }
  s_lcdm_servo_current_duty = 0;
  lcdm_servo_clear_output_guard();
  s_lcdm_servo_current_state = state;
  s_lcdm_servo_ref_velocity = 0;
  lcdm_servo_curve_publish(control_pulse_us, raw_adc, target_adc, feedback_adc, error_adc, 0, event);
  return 0;
}

static int16_t lcdm_servo_loop_update_fast(void)
{
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  PWM_InputSample sample = {0};
#else
  PWM_InputSample sample = PWM_Input_GetSample();
#endif
  bool fresh;
  Board_PotPowerRefresh();
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  lcdm_internal_step_test_sample(&sample);
#else
  if (lcdm_pwm_runtime_internal_enabled())
  {
    lcdm_runtime_pwm_test_sample(&sample);
  }
#endif
  fresh = lcdm_pwm_sample_is_fresh(&sample);
  uint16_t raw_adc;
  uint16_t control_adc;
  uint16_t feedback;
  uint16_t target_adc;
  uint16_t max_duty;
  int16_t duty = 0;
  int16_t error;
  int16_t trajectory_error;
  int16_t velocity;
  LcdmPwmRangeState range_state = LCDM_PWM_RANGE_IN;
  uint16_t control_pulse_us;
  uint16_t pulse_delta = 0U;
  uint16_t frequency_hz = (uint16_t)s_lcdm_driver_params[2].value;
  int32_t raw_q4;
  int32_t v_ref_q4;
  int32_t vel_error_q4;
  int32_t cmd_q4;
  int32_t max_vel_q4 = lcdm_param_i32(s_lcdm_reg_params,
                                      LCDM_REG_PARAM_VMAX,
                                      LCDM_SERVO_TRAJ_MAX_VEL_Q4);
  uint16_t trajectory_accel_q4 = lcdm_param_u16(s_lcdm_reg_params,
                                                LCDM_REG_PARAM_ACCEL,
                                                LCDM_SERVO_TRAJ_ACCEL_Q4);
  int32_t vel_k_num = lcdm_param_i32(s_lcdm_reg_params,
                                     LCDM_REG_PARAM_KV,
                                     LCDM_SERVO_VEL_K_NUM);
  uint16_t moving_ff_duty = lcdm_param_u16(s_lcdm_reg_params,
                                           LCDM_REG_PARAM_FF,
                                           LCDM_SERVO_MOVING_FF_DUTY);
  uint16_t brake_vel_gain = lcdm_param_u16(s_lcdm_step_params,
                                           LCDM_BRAKE_PARAM_VEL_GAIN,
                                           LCDM_SERVO_V3_BRAKE_VEL_GAIN);
  uint16_t brake_min_band = lcdm_param_u16(s_lcdm_step_params,
                                           LCDM_BRAKE_PARAM_MIN_BAND,
                                           LCDM_SERVO_V3_MIN_BRAKE_BAND);
  uint16_t brake_max_band = lcdm_param_u16(s_lcdm_step_params,
                                           LCDM_BRAKE_PARAM_MAX_BAND,
                                           LCDM_SERVO_V3_BRAKE_MAX_BAND);
  uint16_t brake_min_vel_q4 = lcdm_param_u16(s_lcdm_step_params,
                                             LCDM_BRAKE_PARAM_MIN_VEL,
                                             LCDM_SERVO_V3_BRAKE_MIN_VEL_Q4);
  uint16_t brake_high_vel_q4 = lcdm_param_u16(s_lcdm_step_params,
                                              LCDM_BRAKE_PARAM_HOLD_VEL,
                                              LCDM_SERVO_V3_BRAKE_HOLD_VEL_Q4);
  uint16_t learned_brake_accel_q8;
  uint16_t learned_brake_samples;
  uint32_t predicted_stop_distance_q4;
  uint16_t motion_hold_band = lcdm_param_u16(s_lcdm_template_params,
                                             LCDM_HOLD_PARAM_BAND,
                                             LCDM_SERVO_V3_MOTION_HOLD_BAND);
  uint16_t motion_hold_vel_q4 = lcdm_param_u16(s_lcdm_template_params,
                                               LCDM_HOLD_PARAM_VEL,
                                               LCDM_SERVO_V3_MOTION_HOLD_VEL_Q4);
  uint16_t hold_release_band = lcdm_param_u16(s_lcdm_template_params,
                                              LCDM_HOLD_PARAM_RELEASE,
                                              LCDM_SERVO_HOLD_RELEASE_BAND);
  uint16_t lock_max_duty = lcdm_param_u16(s_lcdm_template_params,
                                          LCDM_HOLD_PARAM_LOCK_MAX,
                                          LCDM_SERVO_V3_LOCK_MAX_DUTY);
  uint16_t lock_min_duty = lcdm_param_u16(s_lcdm_template_params,
                                          LCDM_HOLD_PARAM_LOCK_MIN,
                                          LCDM_SERVO_LOCK_LIGHT_BASE_DUTY);
  uint16_t abs_error;
  uint16_t abs_velocity_q4;
  bool target_changed = false;
  bool target_motion_changed = false;
  uint8_t drive_event = LCDM_SERVO_V3_EVENT_DRIVE;
  uint16_t loop_max_duty;
  int32_t duty_calc;
  bool static_lock_mode = false;
  uint16_t approach_band;
  bool moving_toward_target;
  bool crossed_target;
  bool command_step;
  bool static_lock_candidate;
  bool hold_entry_candidate;
  bool hold_entry_confirmed;
  uint16_t v7_settle_band;
  uint16_t v7_static_lock_band;
  uint16_t v7_stop_vel_limit_q4;
  uint16_t approach_duty_limit;
  bool cross_moving_away;
  bool v7_need_prebrake;
  uint32_t now_ms = HAL_GetTick();
  uint32_t loop_elapsed_ms = now_ms - s_lcdm_servo_slew_tick_ms;
  uint32_t stable_elapsed_ms = (loop_elapsed_ms <= 4U) ? loop_elapsed_ms : 5U;
  uint32_t slew_elapsed_ms = loop_elapsed_ms;
  bool customer_profile_direct = false;
  bool motion_phase_override = false;
  bool motion_phase_post_hold = false;

  s_lcdm_servo_slew_tick_ms = now_ms;
  if (slew_elapsed_ms > 4U)
  {
    slew_elapsed_ms = 4U;
  }

  raw_adc = ADC_Feedback_ReadRaw();
#if BOARD_TSSOP20_DEBUG_PINS && SERVO_ENABLE_PA0_POT_POWER
  /* PA0 excites the potentiometer from MCU VDDA: raw ADC is ratiometric.
   * Continue monitoring VDD for the low-rail guard, but do not double-correct position. */
  control_adc = ADC_Feedback_GetControlValue(
      raw_adc, true, Servo_Params_Get()->vdd_nominal_mv, 100U);
#elif BOARD_TSSOP20_DEBUG_PINS
  /* Independent sensor excitation requires VDD normalization. */
  control_adc = ADC_Feedback_GetControlValue(
      raw_adc, false, Servo_Params_Get()->vdd_nominal_mv, 100U);
#else
  control_adc = raw_adc;
#endif
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  g_r01_diag_control_adc = control_adc;
#endif

  if (frequency_hz != s_lcdm_last_hbridge_frequency_hz)
  {
    HBridge_SetFrequency(frequency_hz);
    s_lcdm_last_hbridge_frequency_hz = frequency_hz;
  }

  if (!lcdm_servo_adc_is_valid(raw_adc))
  {
    HBridge_Coast();
    Servo_Adaptive_Update(now_ms, 0, 0, false);
    s_lcdm_servo_current_duty = 0;
    lcdm_servo_clear_output_guard();
    s_lcdm_servo_current_velocity = 0;
    s_lcdm_servo_vel_q4 = 0;
    s_lcdm_servo_ref_velocity = 0;
    s_lcdm_servo_hold_active = 0U;
    s_lcdm_servo_dir_bad_count = 0U;
    s_lcdm_servo_dir_alarm = 0U;
    s_lcdm_servo_filter_seeded = 0U;
    s_lcdm_servo_adc_jump_count = 0U;
    s_lcdm_servo_prev_feedback_adc = 0xFFFFU;
    s_lcdm_servo_velocity_feedback_adc = 0xFFFFU;
    s_lcdm_velocity_observer.tick_ms = 0U;
    s_lcdm_servo_ab_seeded = 0U;
    s_lcdm_servo_prev_target_adc = 0xFFFFU;
    ServoStabilityTimer_Reset(&s_lcdm_servo_hold_deviation_timer);
    ServoStabilityTimer_Reset(&s_lcdm_servo_hold_entry_timer);
    s_lcdm_servo_last_motion_error = 0xFFFFU;
    s_lcdm_servo_motion_start_error = 0U;
    ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
    s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_IDLE;
    s_lcdm_servo_ab_seeded = 0U;
    lcdm_servo_customer_profile_clear(1U); /* ADC invalid */
    if (s_lcdm_servo_adc_lost_count < LCDM_SERVO_ADC_LOST_TRIP_COUNT)
    {
      s_lcdm_servo_adc_lost_count++;
    }
    s_lcdm_servo_current_state = (s_lcdm_servo_adc_lost_count >= LCDM_SERVO_ADC_LOST_TRIP_COUNT) ?
                                 LCDM_SERVO_STATE_ADC_LOST :
                                 LCDM_SERVO_STATE_HOLD;
    lcdm_servo_curve_publish(sample.pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc,
                             raw_adc, (int16_t)((int32_t)s_lcdm_servo_cmd_target_adc - raw_adc),
                             0, LCDM_SERVO_EVENT_ADC_INVALID);
    return 0;
  }
  s_lcdm_servo_adc_lost_count = 0U;

#if BOARD_TSSOP20_DEBUG_PINS
  {
    const ServoParams *adc_params = Servo_Params_Get();
    if (ADC_Feedback_IsVddBelow(adc_params->vdd_nominal_mv,
                                adc_params->vdd_warn_drop_mv, 100U))
    {
      uint16_t fault_feedback = (s_lcdm_servo_filter_seeded != 0U) ?
                                s_lcdm_servo_filtered_feedback_adc : raw_adc;
      int16_t fault_error = (int16_t)((int32_t)s_lcdm_servo_cmd_target_adc -
                                      (int32_t)fault_feedback);
      Servo_Adaptive_Update(now_ms, 0, 0, false);
      return lcdm_servo_stop_publish(control_pulse_us, raw_adc,
                                     s_lcdm_servo_cmd_target_adc,
                                     fault_feedback, fault_error,
                                     LCDM_SERVO_STATE_VDD_LOW,
                                     LCDM_SERVO_EVENT_VDD_LOW, false);
    }
  }
#endif

  if (max_vel_q4 < 16)
  {
    max_vel_q4 = 16;
  }
  if (vel_k_num < 1)
  {
    vel_k_num = 1;
  }

  raw_q4 = (int32_t)control_adc << 4;
  {
    bool fast_observer = (s_lcdm_servo_current_duty != 0) ||
                         (s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_ACCEL) ||
                         (s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_TRACK) ||
                         (s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_BRAKE) ||
                         (s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_RETURN);
    (void)LcdmVelocityObserver_Update(&s_lcdm_velocity_observer, control_adc, now_ms,
                                      fast_observer, &s_lcdm_servo_velocity_feedback_adc,
                                      &s_lcdm_servo_ab_seeded, &s_lcdm_servo_pos_q4,
                                      &s_lcdm_servo_vel_q4, 0, 0);
    if (s_lcdm_servo_ab_seeded == 0U)
    {
      s_lcdm_servo_traj_pos_q4 = raw_q4;
      s_lcdm_servo_traj_vel_q4 = 0;
      s_lcdm_servo_traj_last_update_ms = now_ms;
      s_lcdm_servo_cmd_target_adc = control_adc;
      s_lcdm_servo_ab_seeded = 1U;
    }
  }
  feedback = (uint16_t)(s_lcdm_servo_pos_q4 >> 4);
  velocity = (int16_t)(s_lcdm_servo_vel_q4 / 16);
  s_lcdm_servo_current_velocity = velocity;
  s_lcdm_servo_filtered_feedback_adc = feedback;
  s_lcdm_servo_filter_seeded = 1U;
  lcdm_servo_adc_window_add(feedback);

  Servo_Adaptive_Update(now_ms,
                       (int16_t)s_lcdm_servo_vel_q4,
                       HBridge_GetDuty(),
                       fresh && lcdm_servo_adc_is_valid(raw_adc));

  if (!fresh)
  {
    HBridge_Coast();
    s_lcdm_servo_current_duty = 0;
    lcdm_servo_clear_output_guard();
    s_lcdm_servo_current_velocity = 0;
    s_lcdm_servo_ref_velocity = 0;
    s_lcdm_servo_current_state = (sample.edge_count == 0UL) ? LCDM_SERVO_STATE_NO_PWM : LCDM_SERVO_STATE_BAD;
    s_lcdm_servo_current_range = LCDM_PWM_RANGE_IN;
    ServoStabilityTimer_Reset(&s_lcdm_servo_hold_deviation_timer);
    ServoStabilityTimer_Reset(&s_lcdm_servo_hold_entry_timer);
    s_lcdm_servo_last_motion_error = 0xFFFFU;
    s_lcdm_servo_motion_start_error = 0U;
    ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
    s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_IDLE;
    s_lcdm_servo_traj_pos_q4 = s_lcdm_servo_pos_q4;
    s_lcdm_servo_traj_vel_q4 = 0;
    s_lcdm_servo_traj_last_update_ms = now_ms;
    lcdm_servo_customer_profile_clear(2U); /* input stale/lost */
    lcdm_servo_curve_publish(sample.pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc,
                             feedback, (int16_t)((int32_t)s_lcdm_servo_cmd_target_adc - feedback),
                             0, LCDM_SERVO_EVENT_INPUT_LOST);
    return 0;
  }

#if SERVO_ENABLE_INTERNAL_STEP_TEST
  /* Hard stop the motion diagnostic after its short center-only command cycle. */
  if ((uint32_t)(now_ms - s_lcdm_runtime_pwm_start_ms) >= LCDM_SERVO_R01_COAST_MS)
  {
    return lcdm_servo_stop_publish(sample.pulse_us, raw_adc,
                                   s_lcdm_servo_cmd_target_adc, feedback, 0,
                                   LCDM_SERVO_STATE_HOLD, 3U, false);
  }
#endif

#if SERVO_DIRECTION_PROBE
  HBridge_DirectionProbeService(raw_adc, now_ms);
#endif

  range_state = lcdm_pwm_range_state(sample.pulse_us);
  s_lcdm_servo_current_range = range_state;
  if ((range_state != LCDM_PWM_RANGE_IN) &&
      (s_lcdm_startup_params[LCDM_STARTUP_PARAM_RANGE_MODE].value == LCDM_SERVO_RANGE_RELEASE))
  {
    HBridge_Coast();
    s_lcdm_servo_current_duty = 0;
    lcdm_servo_clear_output_guard();
    s_lcdm_servo_current_velocity = 0;
    s_lcdm_servo_ref_velocity = 0;
    s_lcdm_servo_current_state = LCDM_SERVO_STATE_RANGE_OFF;
    s_lcdm_servo_hold_active = 0U;
    s_lcdm_servo_dir_bad_count = 0U;
    ServoStabilityTimer_Reset(&s_lcdm_servo_hold_deviation_timer);
    ServoStabilityTimer_Reset(&s_lcdm_servo_hold_entry_timer);
    s_lcdm_servo_last_motion_error = 0xFFFFU;
    s_lcdm_servo_motion_start_error = 0U;
    ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
    ServoStabilityTimer_Reset(&s_lcdm_servo_hold_entry_timer);
    s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_IDLE;
    s_lcdm_servo_traj_pos_q4 = s_lcdm_servo_pos_q4;
    s_lcdm_servo_traj_vel_q4 = 0;
    s_lcdm_servo_traj_last_update_ms = now_ms;
    lcdm_servo_customer_profile_clear(3U); /* input range */
    lcdm_servo_curve_publish(sample.pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc,
                             feedback, (int16_t)((int32_t)s_lcdm_servo_cmd_target_adc - feedback),
                             0, LCDM_SERVO_EVENT_INPUT_RANGE);
    return 0;
  }

  control_pulse_us = lcdm_servo_update_latched_pulse(sample.pulse_us, sample.pulse_count);
  target_adc = lcdm_pwm_to_target_adc(control_pulse_us);
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  /* Anchor the synthetic input's neutral pulse to the live feedback before
   * interpreting the first command delta. The factory PWM-to-ADC mapping is
   * not guaranteed to match the simulator's mechanical center. */
  if (s_lcdm_motion_phase_target_offset_adc == 32767)
  {
    uint16_t center_delta = (control_pulse_us > LCDM_SERVO_INPUT_MID_US) ?
                            (uint16_t)(control_pulse_us - LCDM_SERVO_INPUT_MID_US) :
                            (uint16_t)(LCDM_SERVO_INPUT_MID_US - control_pulse_us);
    if (center_delta > 50U)
    {
      s_lcdm_servo_cmd_target_adc = feedback;
      return lcdm_servo_stop_publish(control_pulse_us, raw_adc, feedback,
                                     feedback, 0, LCDM_SERVO_STATE_STARTUP_LOCK,
                                     LCDM_SERVO_EVENT_STARTUP_LOCK, false);
    }
    s_lcdm_motion_phase_target_offset_adc = (int16_t)((int32_t)feedback - (int32_t)target_adc);
  }
  {
    int32_t anchored_target = (int32_t)target_adc + s_lcdm_motion_phase_target_offset_adc;
    if (anchored_target < 0)
    {
      anchored_target = 0;
    }
    else if (anchored_target > 4095)
    {
      anchored_target = 4095;
    }
    target_adc = (uint16_t)anchored_target;
  }
#endif
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  if (s_lcdm_internal_target_offset_adc == 32767)
  {
    uint16_t center_delta = (control_pulse_us > LCDM_SERVO_INPUT_MID_US) ?
                            (uint16_t)(control_pulse_us - LCDM_SERVO_INPUT_MID_US) :
                            (uint16_t)(LCDM_SERVO_INPUT_MID_US - control_pulse_us);
    if (center_delta > 50U)
    {
      s_lcdm_servo_cmd_target_adc = feedback;
      return lcdm_servo_stop_publish(control_pulse_us, raw_adc, feedback,
                                     feedback, 0, LCDM_SERVO_STATE_STARTUP_LOCK,
                                     LCDM_SERVO_EVENT_STARTUP_LOCK, false);
    }
    s_lcdm_internal_target_offset_adc = (int16_t)((int32_t)feedback - (int32_t)target_adc);
    s_lcdm_internal_motion_anchor_adc = feedback;
    s_lcdm_internal_last_guard_adc = feedback;
    s_lcdm_internal_last_guard_ms = now_ms;
    s_lcdm_internal_guard_bad_count = 0U;
    s_lcdm_internal_position_bad_count = 0U;
    s_lcdm_internal_guard_seeded = 1U;
    s_lcdm_internal_motion_locked = 0U;
  }
  {
    int32_t anchored_target = (int32_t)target_adc + s_lcdm_internal_target_offset_adc;
    if (anchored_target < 0)
    {
      anchored_target = 0;
    }
    else if (anchored_target > 4095)
    {
      anchored_target = 4095;
    }
    target_adc = (uint16_t)anchored_target;
  }
  if ((s_lcdm_internal_active_started == 0U) &&
#if SERVO_R01_EXPLICIT_ARM && !SERVO_HBRIDGE_FORCE_COAST
      (g_r01_active_test_arm_request == 1U) &&
#endif
      ((uint32_t)(now_ms - s_lcdm_runtime_pwm_start_ms) >= 30000U))
  {
    uint16_t center_target_adc = lcdm_pwm_to_target_adc(LCDM_SERVO_INTERNAL_TEST_CENTER_US);
    s_lcdm_internal_target_offset_adc = (int16_t)((int32_t)feedback - (int32_t)center_target_adc);
    s_lcdm_internal_motion_anchor_adc = feedback;
    s_lcdm_internal_last_guard_adc = feedback;
    s_lcdm_internal_last_guard_ms = now_ms;
    s_lcdm_internal_guard_bad_count = 0U;
    s_lcdm_internal_position_bad_count = 0U;
    s_lcdm_internal_guard_seeded = 1U;
    s_lcdm_internal_motion_locked = 0U;
    s_lcdm_internal_active_started = 1U;
    target_adc = lcdm_pwm_to_target_adc(control_pulse_us);
    {
      int32_t anchored_target = (int32_t)target_adc + s_lcdm_internal_target_offset_adc;
      if (anchored_target < 0)
      {
        anchored_target = 0;
      }
      else if (anchored_target > 4095)
      {
        anchored_target = 4095;
      }
      target_adc = (uint16_t)anchored_target;
    }
  }
#endif
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  if (g_lcdm_motion_phase_arm_request == SERVO_LCDM_MOTION_PHASE_ARM_MAGIC)
  {
    g_lcdm_motion_phase_arm_request = 0U;
    s_lcdm_motion_phase_armed = 1U;
    s_lcdm_motion_phase_position_guard_latched = 0U;
    s_lcdm_motion_phase_peak_velocity_q4 = 0U;
    g_lcdm_motion_phase_active_loops = 0U;
    g_lcdm_motion_phase_seen_mask = 0U;
    g_lcdm_motion_phase_request_min = INT16_MAX;
    g_lcdm_motion_phase_request_max = INT16_MIN;
    g_lcdm_motion_phase_final_min = INT16_MAX;
    g_lcdm_motion_phase_final_max = INT16_MIN;
    g_lcdm_motion_phase_error_min = INT16_MAX;
    g_lcdm_motion_phase_error_max = INT16_MIN;
    g_lcdm_motion_phase_feedback_min = 4095U;
    g_lcdm_motion_phase_feedback_max = 0U;
    g_lcdm_motion_phase_valid_loops = 0U;
    g_lcdm_motion_phase_exit_reason = 0U;
    g_lcdm_motion_phase_exit_phase = 0U;
    g_lcdm_motion_phase_exit_state = 0U;
    g_lcdm_motion_phase_exit_elapsed_ms = 0U;
    g_lcdm_motion_phase_exit_feedback_adc = 0U;
    g_lcdm_motion_phase_exit_hbridge_duty = 0;
    g_lcdm_motion_phase_exit_count = 0U;
  }
#endif
  if (s_lcdm_servo_last_control_pulse_us != 0xFFFFU)
  {
    pulse_delta = (control_pulse_us > s_lcdm_servo_last_control_pulse_us) ?
                  (uint16_t)(control_pulse_us - s_lcdm_servo_last_control_pulse_us) :
                  (uint16_t)(s_lcdm_servo_last_control_pulse_us - control_pulse_us);
  }
  if (s_lcdm_servo_last_target_adc != 0xFFFFU)
  {
    target_changed = (pulse_delta != 0U);
#if SERVO_ENABLE_INTERNAL_STEP_TEST
    target_motion_changed = (pulse_delta != 0U);
#else
    target_motion_changed = (pulse_delta >= 3U);
#endif
  }
  else
  {
    target_changed = true;
    target_motion_changed = true;
  }

  /* V10.2：目标更新与运动相位重启仍分开处理。
   * 1-2us 更新目标，但不屏蔽 HOLD/静态纠偏；>=3us 才重启运动相位。
   * 来源为反汇编重建，并非找回了原始逐字节对应的 C 文件。 */
  command_step = target_motion_changed;
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  /* Keep a 1-3 us diagnostic command active for its full generated plateau. */
  if (control_pulse_us != LCDM_SERVO_INTERNAL_TEST_CENTER_US)
  {
    command_step = true;
  }
#endif
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  if (s_lcdm_motion_phase_armed != 0U &&
      s_lcdm_servo_customer_active == 0U &&
      pulse_delta >= LCDM_SERVO_CUSTOMER_STEP_US)
  {
    /* Rebase each one-shot on the actual position before applying the
     * mapped command delta. Residual travel from earlier shots must not
     * change the requested displacement of the next shot. */
    uint16_t previous_mapped = lcdm_pwm_to_target_adc(s_lcdm_servo_last_control_pulse_us);
    int32_t anchored_target = (int32_t)feedback + lcdm_pwm_to_target_adc(control_pulse_us) -
                              previous_mapped;
    s_lcdm_motion_phase_target_offset_adc = (int16_t)((int32_t)feedback - previous_mapped);
    if (anchored_target < 0) anchored_target = 0;
    else if (anchored_target > 4095) anchored_target = 4095;
    target_adc = (uint16_t)anchored_target;
  }
#endif
  if (target_changed)
  {
    s_lcdm_servo_cmd_target_adc = target_adc;
  }
  if (target_motion_changed)
  {
    if (s_lcdm_servo_last_target_adc != 0xFFFFU)
    {
      lcdm_servo_curve_log_trigger(HAL_GetTick());
    }
    uint16_t motion_error = (target_adc > feedback) ?
                            (uint16_t)(target_adc - feedback) :
                            (uint16_t)(feedback - target_adc);
    s_lcdm_servo_hold_active = 0U;
    s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_ACCEL;
    s_lcdm_servo_move_dir = (target_adc > feedback) ? 1 : ((target_adc < feedback) ? -1 : 0);
    s_lcdm_servo_motion_dir = s_lcdm_servo_move_dir;
    s_lcdm_servo_overshoot_adc = 0U;
    s_lcdm_servo_last_motion_error = motion_error;
    s_lcdm_servo_motion_start_error = motion_error;
    ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
    ServoStabilityTimer_Reset(&s_lcdm_servo_hold_entry_timer);
    s_lcdm_servo_traj_pos_q4 = s_lcdm_servo_pos_q4;
    s_lcdm_servo_traj_vel_q4 = 0;
    s_lcdm_servo_traj_last_update_ms = now_ms;
    s_servo_curve_static_lock_logged = 0U;
    if ((pulse_delta >= LCDM_SERVO_CUSTOMER_STEP_US) &&
        (s_lcdm_servo_move_dir != 0))
    {
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
      if ((s_lcdm_motion_phase_armed != 0U) &&
          LcdmMotionPhase_ArmEdgeReady(pulse_delta,
                                       LCDM_SERVO_CUSTOMER_STEP_US,
                                       motion_error, 8U))
      {
        s_lcdm_servo_customer_active = 1U;
        s_lcdm_servo_customer_dir = s_lcdm_servo_move_dir;
        s_lcdm_servo_customer_start_ms = now_ms;
        s_lcdm_motion_phase_armed = 0U;
        s_lcdm_motion_phase_start_adc = feedback;
        g_lcdm_motion_phase_target_adc = target_adc;
        g_lcdm_motion_phase_stop_flags = 0U;
        s_lcdm_motion_phase_soft_brake = false;
        s_lcdm_motion_phase_corrected = false;
        s_lcdm_motion_phase_guard_waiting = false;
        s_lcdm_motion_phase_position_guard_latched = 0U;
        s_lcdm_motion_phase_peak_velocity_q4 = 0U;
        s_lcdm_motion_phase_brake_hold_until_ms = 0U;
        s_lcdm_motion_phase_brake_dir = 0;
        s_lcdm_motion_phase = LCDM_MOTION_PHASE_COAST;
        lcdm_motion_phase_trace_begin(now_ms);
      }
#else
      s_lcdm_servo_customer_active = 1U;
      s_lcdm_servo_customer_dir = s_lcdm_servo_move_dir;
      s_lcdm_servo_customer_start_ms = now_ms;
#endif
    }
    else
    {
      if ((pulse_delta >= LCDM_SERVO_CUSTOMER_STEP_US) ||
          (s_lcdm_servo_customer_active == 0U))
      {
        lcdm_servo_customer_profile_clear(4U); /* target edge / no armed motion */
      }
    }
  }
  s_lcdm_servo_last_target_adc = target_adc;
  s_lcdm_servo_last_control_pulse_us = control_pulse_us;

#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  motion_phase_override = (s_lcdm_servo_customer_active != 0U);
  if ((g_lcdm_motion_phase_exit_reason == (uint8_t)(10U + LCDM_MOTION_PHASE_COAST)) &&
      ((uint32_t)(now_ms - s_lcdm_servo_customer_start_ms) <
       SERVO_LCDM_MOTION_PHASE_TIMEOUT_MS))
  {
    /* Keep the ordinary position controller alive after the planner's first
     * zero-speed capture. A coasted gearbox can rebound after that snapshot. */
    motion_phase_post_hold = true;
    s_lcdm_servo_cmd_target_adc = g_lcdm_motion_phase_target_adc;
  }
  if (!motion_phase_override && !motion_phase_post_hold)
  {
    lcdm_motion_phase_trace_sample(now_ms, raw_adc, feedback,
        s_lcdm_servo_vel_q4, g_lcdm_motion_phase_requested_duty,
        HBridge_GetDuty(), s_lcdm_motion_phase);
    return lcdm_servo_stop_publish(control_pulse_us, raw_adc,
                                   s_lcdm_servo_cmd_target_adc, feedback,
                                   (int16_t)((int32_t)s_lcdm_servo_cmd_target_adc - feedback),
                                   LCDM_SERVO_STATE_HOLD, 3U, false);
  }
#endif

  error = (int16_t)((int32_t)s_lcdm_servo_cmd_target_adc - (int32_t)feedback);
  abs_error = (error < 0) ? (uint16_t)(-error) : (uint16_t)error;
#if SERVO_ENABLE_INTERNAL_STEP_TEST && !SERVO_HBRIDGE_FORCE_COAST
  /* The one-shot center diagnostic must stay coasted after its 38 s window. */
  if ((uint32_t)(now_ms - s_lcdm_runtime_pwm_start_ms) >= LCDM_SERVO_R01_COAST_MS)
  {
    return lcdm_servo_stop_publish(control_pulse_us, raw_adc,
                                   s_lcdm_servo_cmd_target_adc, feedback, error,
                                   LCDM_SERVO_STATE_HOLD, 3U, true);
  }
#endif
#if SERVO_ENABLE_INTERNAL_STEP_TEST && !SERVO_HBRIDGE_FORCE_COAST
  {
    uint32_t test_elapsed = (uint32_t)(now_ms - s_lcdm_runtime_pwm_start_ms);
    if (s_lcdm_internal_active_started != 0U && test_elapsed < LCDM_SERVO_R01_COAST_MS)
    {
      int16_t displacement = (int16_t)((int32_t)feedback - (int32_t)s_lcdm_internal_motion_anchor_adc);
      uint16_t abs_displacement = (displacement < 0) ? (uint16_t)(-displacement) : (uint16_t)displacement;
      if ((s_lcdm_internal_drive_started != 0U) &&
          ((uint32_t)(now_ms - s_lcdm_internal_last_guard_ms) >= 50U))
      {
        int16_t feedback_delta = (int16_t)((int32_t)feedback - (int32_t)s_lcdm_internal_last_guard_adc);
        /* Ignore 1–3 ADC quantization/noise reversals; require a persistent >=4-count trend. */
        bool moving_away = ((error >= 4) && (feedback_delta <= -4)) ||
                          ((error <= -4) && (feedback_delta >= 4));
        if (abs_displacement >= 8U)
        {
          if (s_lcdm_internal_position_bad_count < 2U)
          {
            s_lcdm_internal_position_bad_count++;
          }
          if (s_lcdm_internal_position_bad_count >= 2U)
          {
            if (s_lcdm_internal_motion_locked == 0U)
            {
              g_r01_diag_lock_reason = 1U;
              g_r01_diag_lock_feedback = feedback;
              g_r01_diag_lock_error = error;
              g_r01_diag_lock_displacement = displacement;
            }
            s_lcdm_internal_motion_locked = 1U;
          }
        }
        else
        {
          s_lcdm_internal_position_bad_count = 0U;
        }
        if (moving_away)
        {
          if (s_lcdm_internal_guard_bad_count < 3U)
          {
            s_lcdm_internal_guard_bad_count++;
          }
          if (s_lcdm_internal_guard_bad_count >= 3U)
          {
            if (s_lcdm_internal_motion_locked == 0U)
            {
              g_r01_diag_lock_reason = 2U;
              g_r01_diag_lock_feedback = feedback;
              g_r01_diag_lock_error = error;
              g_r01_diag_lock_displacement = displacement;
            }
            s_lcdm_internal_motion_locked = 1U;
          }
        }
        else
        {
          s_lcdm_internal_guard_bad_count = 0U;
        }
        s_lcdm_internal_last_guard_adc = feedback;
        s_lcdm_internal_last_guard_ms = now_ms;
      }
      if (s_lcdm_internal_motion_locked != 0U)
      {
        return lcdm_servo_stop_publish(control_pulse_us, raw_adc,
                                       s_lcdm_servo_cmd_target_adc, feedback, error,
                                       LCDM_SERVO_STATE_DIR_ALARM, 8U, false);
      }
    }
  }
#endif
  abs_velocity_q4 = (s_lcdm_servo_vel_q4 < 0) ?
                    (uint16_t)(-s_lcdm_servo_vel_q4) :
                    (uint16_t)s_lcdm_servo_vel_q4;
  if ((s_lcdm_servo_move_dir > 0) && (feedback > s_lcdm_servo_cmd_target_adc))
  {
    uint16_t over = (uint16_t)(feedback - s_lcdm_servo_cmd_target_adc);
    if (over > s_lcdm_servo_overshoot_adc)
    {
      s_lcdm_servo_overshoot_adc = over;
    }
  }
  else if ((s_lcdm_servo_move_dir < 0) && (feedback < s_lcdm_servo_cmd_target_adc))
  {
    uint16_t over = (uint16_t)(s_lcdm_servo_cmd_target_adc - feedback);
    if (over > s_lcdm_servo_overshoot_adc)
    {
      s_lcdm_servo_overshoot_adc = over;
    }
  }

  max_duty = (uint16_t)s_lcdm_driver_params[3].value;
  if (max_duty > HBRIDGE_DUTY_MAX)
	  {
	    max_duty = HBRIDGE_DUTY_MAX;
	  }
  loop_max_duty = max_duty;

  cmd_q4 = (int32_t)s_lcdm_servo_cmd_target_adc << 4;
  LcdmTrajectory_Update(now_ms, cmd_q4, s_lcdm_servo_pos_q4,
                        (uint16_t)max_vel_q4, trajectory_accel_q4,
                        &s_lcdm_servo_traj_last_update_ms,
                        &s_lcdm_servo_traj_pos_q4,
                        &s_lcdm_servo_traj_vel_q4);
  {
    int32_t trajectory_error_q4 = s_lcdm_servo_traj_pos_q4 - ((int32_t)feedback << 4);
    trajectory_error = (int16_t)(trajectory_error_q4 / 16);
  }

  if (s_lcdm_servo_motion_dir == 0)
  {
    s_lcdm_servo_motion_dir = (error > 0) ? 1 : ((error < 0) ? -1 : 0);
  }
  crossed_target = ((s_lcdm_servo_motion_dir > 0) && (error < 0)) ||
                   ((s_lcdm_servo_motion_dir < 0) && (error > 0));
  moving_toward_target = ((error > 0) && (s_lcdm_servo_vel_q4 > (int32_t)brake_min_vel_q4)) ||
                          ((error < 0) && (s_lcdm_servo_vel_q4 < -(int32_t)brake_min_vel_q4));
  if (s_lcdm_servo_vel_q4 >= 0)
  {
    learned_brake_accel_q8 = g_servo_adaptive_brake_accel_q8_forward;
    learned_brake_samples = g_servo_adaptive_brake_samples_forward;
  }
  else
  {
    learned_brake_accel_q8 = g_servo_adaptive_brake_accel_q8_reverse;
    learned_brake_samples = g_servo_adaptive_brake_samples_reverse;
  }
  predicted_stop_distance_q4 = LcdmBrakePredictor_StoppingDistanceQ4(
      abs_velocity_q4, learned_brake_accel_q8, learned_brake_samples, 8U, 4U);
  approach_band = (uint16_t)(brake_min_band + (abs_velocity_q4 * brake_vel_gain) / 3U);
  if (approach_band > brake_max_band)
  {
    approach_band = brake_max_band;
  }
  v7_settle_band = (uint16_t)(hold_release_band + motion_hold_band);
  /* V10.1 现场读数显示 142 ADC 偏差仍被宽静态锁定带接受为零输出。
   * 用正常退出带加运动保持带，限制无纠偏静止区；锁定输出仍受低占空限制。 */
  v7_static_lock_band = v7_settle_band;
  cross_moving_away = ((error > 0) && (s_lcdm_servo_vel_q4 < -(int32_t)motion_hold_vel_q4)) ||
                      ((error < 0) && (s_lcdm_servo_vel_q4 > (int32_t)motion_hold_vel_q4));
  if (abs_error >= approach_band)
  {
    v7_stop_vel_limit_q4 = (uint16_t)max_vel_q4;
  }
  else
  {
    v7_stop_vel_limit_q4 = (uint16_t)(((uint32_t)abs_error * (uint32_t)max_vel_q4) /
                                      (uint32_t)approach_band);
    if (v7_stop_vel_limit_q4 < motion_hold_vel_q4)
    {
      v7_stop_vel_limit_q4 = motion_hold_vel_q4;
    }
  }
  v7_need_prebrake = moving_toward_target &&
                     ((abs_velocity_q4 > (uint16_t)(v7_stop_vel_limit_q4 + brake_high_vel_q4)) ||
                      (predicted_stop_distance_q4 >= ((uint32_t)abs_error << 4)));
  static_lock_candidate = (!command_step) &&
                          ((s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_HOLD) ||
                           (s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_LOCK)) &&
                          (abs_error > v7_static_lock_band);
  static_lock_mode = static_lock_candidate;
  if (static_lock_candidate && (s_lcdm_servo_v3_phase != LCDM_SERVO_V3_PHASE_LOCK))
  {
    static_lock_mode = ServoStabilityTimer_Update(&s_lcdm_servo_hold_deviation_timer,
                                                  true, stable_elapsed_ms, 8U, 4U);
  }
  else if (!static_lock_candidate)
  {
    (void)ServoStabilityTimer_Update(&s_lcdm_servo_hold_deviation_timer,
                                    false, 0U, 8U, 4U);
  }
  else
  {
    static_lock_mode = true;
  }

  hold_entry_candidate = (!command_step) &&
    (((abs_error <= hold_release_band) &&
      (abs_velocity_q4 <= motion_hold_vel_q4)) ||
     (((s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_HOLD) ||
       (s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_LOCK)) &&
      (!static_lock_mode) && (abs_error <= v7_static_lock_band) &&
      (abs_velocity_q4 <= (uint16_t)(brake_high_vel_q4 + 32U))) ||
     ((crossed_target || static_lock_candidate) && (!static_lock_mode) &&
      (abs_error <= v7_settle_band) &&
      (abs_velocity_q4 <= (uint16_t)(motion_hold_vel_q4 + 16U))) ||
     ((!static_lock_mode) && (s_lcdm_servo_overshoot_adc != 0U) &&
      (abs_error <= LCDM_SERVO_V3_OVERSHOOT_HOLD_BAND) &&
      (abs_velocity_q4 <= (uint16_t)(brake_high_vel_q4 + 32U))));
  hold_entry_confirmed = ServoStabilityTimer_Update(&s_lcdm_servo_hold_entry_timer,
                                                   hold_entry_candidate,
                                                   stable_elapsed_ms, 8U, 4U);

  duty_calc = 0;
  v_ref_q4 = 0;
  if (static_lock_mode)
  {
    if (s_servo_curve_static_lock_logged == 0U)
    {
      if (s_servo_curve_log_active == 0U)
      {
        lcdm_servo_curve_log_trigger(HAL_GetTick());
      }
      s_servo_curve_static_lock_logged = 1U;
    }
    s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_LOCK;
    s_lcdm_servo_hold_active = 0U;
    loop_max_duty = (loop_max_duty < lock_max_duty) ? loop_max_duty : lock_max_duty;
  }
  else if (abs_error <= hold_release_band)
  {
    s_servo_curve_static_lock_logged = 0U;
  }

  if ((!command_step) &&
      (!motion_phase_override) &&
      hold_entry_confirmed &&
      (abs_error <= hold_release_band) &&
      (abs_velocity_q4 <= motion_hold_vel_q4))
  {
    lcdm_servo_enter_hold(control_pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc, feedback, error, 2U);
    return 0;
  }

  if ((!command_step) &&
      (!motion_phase_override) &&
      hold_entry_confirmed &&
      ((s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_HOLD) ||
       (s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_LOCK)) &&
      (!static_lock_mode) &&
      (abs_error <= v7_static_lock_band) &&
      (abs_velocity_q4 <= (uint16_t)(brake_high_vel_q4 + 32U)))
  {
    lcdm_servo_enter_hold(control_pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc, feedback, error, 2U);
    return 0;
  }

  if ((!command_step) &&
      (!motion_phase_override) &&
      hold_entry_confirmed &&
      (crossed_target || static_lock_candidate) &&
      (!static_lock_mode) &&
      (abs_error <= v7_settle_band) &&
      (abs_velocity_q4 <= (uint16_t)(motion_hold_vel_q4 + 16U)))
  {
    lcdm_servo_enter_hold(control_pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc, feedback, error, 2U);
    return 0;
  }

  if ((!command_step) &&
      (!motion_phase_override) &&
      hold_entry_confirmed &&
      (!static_lock_mode) &&
      (s_lcdm_servo_overshoot_adc != 0U) &&
      (abs_error <= LCDM_SERVO_V3_OVERSHOOT_HOLD_BAND) &&
      (abs_velocity_q4 <= (uint16_t)(brake_high_vel_q4 + 32U)))
  {
    ServoStabilityTimer hold_deviation_timer = s_lcdm_servo_hold_deviation_timer;
    lcdm_servo_enter_hold(control_pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc, feedback, error, 2U);
    s_lcdm_servo_hold_deviation_timer = hold_deviation_timer;
    return 0;
  }

#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  if (motion_phase_override)
  {
    LcdmMotionPhaseInput phase_input;
    LcdmMotionPhaseConfig phase_config;
    LcdmMotionPhaseOutput phase_output;
    uint32_t stop_band_q4 = (uint32_t)motion_hold_band * 16U;
    uint32_t settle_band_q4 = ((uint32_t)hold_release_band + motion_hold_band) * 16U;
    uint32_t approach_distance_q4 = (uint32_t)approach_band * 16U;
    uint32_t fallback_brake_distance_q4;
    uint32_t max_velocity = max_vel_q4;
    uint32_t phase_velocity_limit;

    const uint16_t position_limit = SERVO_LCDM_MOTION_PHASE_POSITION_LIMIT_ADC;
    const uint16_t guard_trigger_limit = (position_limit > 6U) ?
        (uint16_t)(position_limit - 6U) : position_limit;
    const uint16_t displacement = (feedback >= s_lcdm_motion_phase_start_adc) ?
        (uint16_t)(feedback - s_lcdm_motion_phase_start_adc) :
        (uint16_t)(s_lcdm_motion_phase_start_adc - feedback);
    const int32_t remaining_along = (int32_t)error * s_lcdm_servo_customer_dir;
    const int32_t speed_along_q4 = s_lcdm_servo_vel_q4 * s_lcdm_servo_customer_dir;

    /* Use a tighter stop band for the diagnostic than the production HOLD release. */
    if (stop_band_q4 > 5U * 16U) stop_band_q4 = 5U * 16U;
    if (stop_band_q4 > 65535U) stop_band_q4 = 65535U;
    if (settle_band_q4 > 65535U) settle_band_q4 = 65535U;
    if (settle_band_q4 < stop_band_q4) settle_band_q4 = stop_band_q4;
    if (approach_distance_q4 > 65535U) approach_distance_q4 = 65535U;
    /* Keep an extra lead for the untrained-model fallback. The qualified
     * prediction path uses brake_margin_q4 below. */
    fallback_brake_distance_q4 = approach_distance_q4 + (8U * 16U);
    if (fallback_brake_distance_q4 > 65535U) fallback_brake_distance_q4 = 65535U;
    if (max_velocity > 65535U) max_velocity = 65535U;
    if (max_velocity < 2U) max_velocity = 2U;
    phase_velocity_limit = max_velocity;
    if ((s_lcdm_motion_phase_peak_velocity_q4 > (motion_hold_vel_q4 + 1U)) &&
        (s_lcdm_motion_phase_peak_velocity_q4 < phase_velocity_limit))
    {
      /* Scale diagnostic counter-torque against this mechanism's measured
       * speed, not the product-wide speed ceiling. At low-speed bench motion,
       * the latter collapsed brake duty below the H-bridge reversal threshold. */
      phase_velocity_limit = s_lcdm_motion_phase_peak_velocity_q4;
    }

    phase_input.elapsed_ms = now_ms - s_lcdm_servo_customer_start_ms;
    phase_input.error_q4 = (int32_t)error * 16;
    phase_input.velocity_q4 = s_lcdm_servo_vel_q4;
    {
      uint32_t abs_velocity_q4 = (phase_input.velocity_q4 < 0) ?
          (uint32_t)(-(int64_t)phase_input.velocity_q4) :
          (uint32_t)phase_input.velocity_q4;
      if (abs_velocity_q4 > s_lcdm_motion_phase_peak_velocity_q4)
      {
        s_lcdm_motion_phase_peak_velocity_q4 =
            (abs_velocity_q4 > UINT16_MAX) ? UINT16_MAX : (uint16_t)abs_velocity_q4;
      }
    }
    phase_input.stop_distance_q4 = predicted_stop_distance_q4;
    phase_input.previous_phase = s_lcdm_motion_phase_guard_waiting ?
        LCDM_MOTION_PHASE_COAST : s_lcdm_motion_phase;
    phase_input.previous_signed_duty_permille = HBridge_GetDuty();
    phase_input.feedback_valid = lcdm_servo_adc_is_valid(raw_adc) && fresh;
    phase_input.stop_model_valid = (learned_brake_samples >= 8U) &&
                                   (learned_brake_accel_q8 != 0U);

    phase_config.hard_timeout_ms = SERVO_LCDM_MOTION_PHASE_TIMEOUT_MS;
    phase_config.stop_error_band_q4 = (uint16_t)stop_band_q4;
    phase_config.settle_error_band_q4 = (uint16_t)settle_band_q4;
    phase_config.stop_velocity_band_q4 = (motion_hold_vel_q4 < (phase_velocity_limit - 1U)) ?
                                         motion_hold_vel_q4 : (uint16_t)(phase_velocity_limit - 1U);
    phase_config.max_velocity_q4 = (uint16_t)phase_velocity_limit;
    /* The 8-count travel guard was crossed before the measured brake began.
     * Advance predicted braking substantially; the directional guard below
     * prevents any post-latch re-acceleration. */
    phase_config.brake_margin_q4 = 32U * 16U;
    phase_config.fallback_brake_distance_q4 = (uint16_t)fallback_brake_distance_q4;
    phase_config.max_duty_permille = SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE;
    {
      uint16_t directional_drive_duty = SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE;
      phase_config.drive_duty_permille = directional_drive_duty;
      phase_config.untrained_drive_duty_permille = directional_drive_duty;
    }
    phase_config.brake_duty_permille = SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE;
    phase_config.settle_duty_permille = 80U;
    phase_config.approach_distance_q4 = (uint16_t)approach_distance_q4;
    phase_config.approach_min_duty_permille = SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE;

    if (displacement >= guard_trigger_limit)
    {
      s_lcdm_motion_phase_position_guard_latched = 1U;
      g_lcdm_motion_phase_stop_flags |= 2U;
    }
    if (speed_along_q4 >= 8 && remaining_along <=
        (speed_along_q4 * (int32_t)(LCDM_SERVO_REVERSE_DEAD_MS + 8U) + 15) / 16)
    {
      s_lcdm_motion_phase_soft_brake = true;
    }
    if (s_lcdm_motion_phase_corrected)
    {
      /* Residual correction must work on either side of the target. Keep the
       * phase planner active while the absolute position error is outside
       * the stop band, but cap residual torque below the initial 300-permille
       * drive. A 180-permille cap stalled on one repeat, so allow 220 here
       * while still preventing the residual path from using full initial torque. */
      s_lcdm_motion_phase_soft_brake = (abs_error <= 5U);
      if (phase_config.drive_duty_permille > 220U)
      {
        phase_config.drive_duty_permille = 220U;
      }
      if (phase_config.untrained_drive_duty_permille > 220U)
      {
        phase_config.untrained_drive_duty_permille = 220U;
      }
      if (phase_config.brake_duty_permille > 220U)
      {
        phase_config.brake_duty_permille = 220U;
      }
      if (phase_config.approach_min_duty_permille > 220U)
      {
        phase_config.approach_min_duty_permille = 220U;
      }
    }

    if (s_lcdm_motion_phase_position_guard_latched || s_lcdm_motion_phase_soft_brake)
    {
      /* The soft brake requests deceleration without writing the travel latch. */
      phase_output = LcdmMotionPhase_UpdatePositionGuarded(
          &phase_input, &phase_config, 1U, 1U,
          s_lcdm_motion_phase_peak_velocity_q4, 0);
    }
    else
    {
      phase_output = LcdmMotionPhase_Update(&phase_input, &phase_config);
      if (phase_output.phase == LCDM_MOTION_PHASE_REVERSE_BRAKE)
      {
        /* Once counter-torque starts, stay in the guarded coast/capture path
         * before allowing a residual target correction. Avoid full-drive /
         * reverse-brake chatter as the filtered speed crosses zero. */
        s_lcdm_motion_phase_soft_brake = true;
      }
      if (s_lcdm_motion_phase_corrected && remaining_along > 5 &&
          (phase_output.phase == LCDM_MOTION_PHASE_DRIVE ||
           phase_output.phase == LCDM_MOTION_PHASE_SETTLE))
      {
        /* Residual correction must exceed this motor's measured breakaway
         * demand after a counter-torque pulse; retain the configured motion
         * cap and independent travel/time guards. */
        const uint16_t cap = SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE;
        int16_t requested_duty = phase_output.signed_duty_permille;
        if (requested_duty > (int16_t)cap)
        {
          requested_duty = (int16_t)cap;
        }
        else if (requested_duty < -(int16_t)cap)
        {
          requested_duty = -(int16_t)cap;
        }
        phase_output.signed_duty_permille = requested_duty;
      }
    }
    if ((phase_output.phase == LCDM_MOTION_PHASE_SETTLE) &&
        (((uint32_t)abs_error * 16U) > phase_config.stop_error_band_q4))
    {
      int16_t settle_min = 180;
      int16_t requested_duty = phase_output.signed_duty_permille;
      if ((requested_duty > 0) && (requested_duty < settle_min))
      {
        phase_output.signed_duty_permille = settle_min;
      }
      else if ((requested_duty < 0) && (requested_duty > -settle_min))
      {
        phase_output.signed_duty_permille = -settle_min;
      }
    }
    if (phase_output.phase == LCDM_MOTION_PHASE_REVERSE_BRAKE)
    {
      if (s_lcdm_motion_phase_brake_hold_until_ms == 0U)
      {
        s_lcdm_motion_phase_brake_hold_until_ms = now_ms +
            LCDM_SERVO_REVERSE_DEAD_MS + 16U;
        s_lcdm_motion_phase_brake_dir = (phase_output.signed_duty_permille > 0) ? 1 : -1;
      }
    }
    if (phase_input.feedback_valid &&
        (phase_output.phase != LCDM_MOTION_PHASE_FAULT) &&
        (phase_output.phase != LCDM_MOTION_PHASE_TIMEOUT) &&
        (s_lcdm_motion_phase_brake_hold_until_ms != 0U) &&
        ((int32_t)(now_ms - s_lcdm_motion_phase_brake_hold_until_ms) < 0))
    {
      uint16_t brake_duty = SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE;
      if (brake_duty < LCDM_SERVO_REVERSE_MIN_DUTY)
      {
        brake_duty = LCDM_SERVO_REVERSE_MIN_DUTY;
      }
      phase_output.phase = LCDM_MOTION_PHASE_REVERSE_BRAKE;
      phase_output.signed_duty_permille = (int16_t)(s_lcdm_motion_phase_brake_dir *
                                                     (int16_t)brake_duty);
    }
    else if (!phase_input.feedback_valid ||
             ((s_lcdm_motion_phase_brake_hold_until_ms != 0U) &&
              ((int32_t)(now_ms - s_lcdm_motion_phase_brake_hold_until_ms) >= 0)))
    {
      s_lcdm_motion_phase_brake_hold_until_ms = 0U;
      s_lcdm_motion_phase_brake_dir = 0;
    }
    if ((s_lcdm_motion_phase_position_guard_latched || s_lcdm_motion_phase_soft_brake) &&
        phase_output.phase != LCDM_MOTION_PHASE_TIMEOUT &&
        phase_output.phase != LCDM_MOTION_PHASE_FAULT)
    {
      uint16_t guard_stop_velocity_q4 = s_lcdm_motion_phase_peak_velocity_q4 / 4U;
      if (guard_stop_velocity_q4 == 0U) guard_stop_velocity_q4 = 1U;
      if (guard_stop_velocity_q4 > phase_config.stop_velocity_band_q4)
        guard_stop_velocity_q4 = phase_config.stop_velocity_band_q4;
      bool braking = phase_output.phase == LCDM_MOTION_PHASE_REVERSE_BRAKE &&
                     speed_along_q4 > (int32_t)guard_stop_velocity_q4 &&
                     (!s_lcdm_motion_phase_guard_waiting ||
                      now_ms - s_lcdm_motion_phase_guard_coast_ms >= LCDM_SERVO_REVERSE_DEAD_MS);
      if (braking)
      {
        s_lcdm_motion_phase_guard_waiting = false;
      }
      else
      {
        int32_t drift = (int32_t)feedback - s_lcdm_motion_phase_guard_quiet_adc;
        /* A single low speed reading can occur while the gear train is still
         * moving. Keep watching at zero output and brake again if it resumes. */
        if (!s_lcdm_motion_phase_guard_waiting)
        {
          s_lcdm_motion_phase_guard_coast_ms = now_ms;
        }
        if (!s_lcdm_motion_phase_guard_waiting || drift < -3 || drift > 3)
        {
          s_lcdm_motion_phase_guard_waiting = true;
          s_lcdm_motion_phase_guard_quiet_adc = feedback;
          s_lcdm_motion_phase_guard_quiet_ms = now_ms;
        }
        phase_output.signed_duty_permille = 0;
        phase_output.phase = (now_ms - s_lcdm_motion_phase_guard_quiet_ms >= 20U) ?
            LCDM_MOTION_PHASE_COAST : LCDM_MOTION_PHASE_BRAKE_COAST;
        if (phase_output.phase == LCDM_MOTION_PHASE_COAST &&
            !s_lcdm_motion_phase_position_guard_latched &&
            !s_lcdm_motion_phase_corrected && abs_error > 5U &&
            (uint32_t)displacement + 12U < position_limit)
        {
          s_lcdm_motion_phase_guard_waiting = false;
          s_lcdm_motion_phase_soft_brake = false;
          s_lcdm_motion_phase_corrected = true;
          g_lcdm_motion_phase_stop_flags |= 1U;
          phase_output.phase = LCDM_MOTION_PHASE_BRAKE_COAST;
        }
      }
    }
    if (s_lcdm_motion_phase_position_guard_latched)
    {
      int32_t travel_dir = (g_lcdm_motion_phase_target_adc >=
                           s_lcdm_motion_phase_start_adc) ? 1 : -1;
      if ((int32_t)phase_output.signed_duty_permille * travel_dir > 0)
      {
        /* Once the hard travel guard latches, never re-accelerate toward the
         * requested position while noisy velocity crosses zero. */
        phase_output.signed_duty_permille = 0;
        phase_output.phase = LCDM_MOTION_PHASE_BRAKE_COAST;
      }
    }
    s_lcdm_motion_phase = phase_output.phase;
    duty_calc = phase_output.signed_duty_permille;
    g_lcdm_motion_phase_requested_duty = phase_output.signed_duty_permille;
    g_lcdm_motion_phase_error_adc = error;
    g_lcdm_motion_phase_feedback_valid = phase_input.feedback_valid ? 1U : 0U;
    if (g_lcdm_motion_phase_active_loops < UINT16_MAX)
    {
      g_lcdm_motion_phase_active_loops++;
    }
    g_lcdm_motion_phase_seen_mask |= (uint8_t)(1U << (uint8_t)phase_output.phase);
    if (phase_output.signed_duty_permille < g_lcdm_motion_phase_request_min)
      g_lcdm_motion_phase_request_min = phase_output.signed_duty_permille;
    if (phase_output.signed_duty_permille > g_lcdm_motion_phase_request_max)
      g_lcdm_motion_phase_request_max = phase_output.signed_duty_permille;
    if (error < g_lcdm_motion_phase_error_min) g_lcdm_motion_phase_error_min = error;
    if (error > g_lcdm_motion_phase_error_max) g_lcdm_motion_phase_error_max = error;
    if (feedback < g_lcdm_motion_phase_feedback_min) g_lcdm_motion_phase_feedback_min = feedback;
    if (feedback > g_lcdm_motion_phase_feedback_max) g_lcdm_motion_phase_feedback_max = feedback;
    if (phase_input.feedback_valid && (g_lcdm_motion_phase_valid_loops < UINT16_MAX))
      g_lcdm_motion_phase_valid_loops++;
    drive_event = (phase_output.phase == LCDM_MOTION_PHASE_REVERSE_BRAKE) ?
                  LCDM_SERVO_V3_EVENT_BRAKE :
                  ((phase_output.phase == LCDM_MOTION_PHASE_SETTLE) ?
                   LCDM_SERVO_V3_EVENT_DECEL : LCDM_SERVO_V3_EVENT_DRIVE);
    if ((phase_output.phase == LCDM_MOTION_PHASE_COAST) ||
        (phase_output.phase == LCDM_MOTION_PHASE_TIMEOUT) ||
        (phase_output.phase == LCDM_MOTION_PHASE_FAULT))
    {
      lcdm_servo_customer_profile_clear((uint8_t)(10U + (uint8_t)phase_output.phase));
      if ((phase_output.phase == LCDM_MOTION_PHASE_COAST) &&
          ((uint32_t)(now_ms - s_lcdm_servo_customer_start_ms) <
           SERVO_LCDM_MOTION_PHASE_TIMEOUT_MS))
      {
        motion_phase_post_hold = true;
        motion_phase_override = false;
      }
      else
      {
        lcdm_motion_phase_trace_sample(now_ms, raw_adc, feedback,
            s_lcdm_servo_vel_q4, 0, 0, phase_output.phase);
        return lcdm_servo_stop_publish(control_pulse_us, raw_adc,
                                       s_lcdm_servo_cmd_target_adc, feedback, error,
                                       LCDM_SERVO_STATE_HOLD, 3U, false);
      }
    }
    s_lcdm_servo_v3_phase = (phase_output.phase == LCDM_MOTION_PHASE_REVERSE_BRAKE) ?
                            LCDM_SERVO_V3_PHASE_BRAKE :
                            ((phase_output.phase == LCDM_MOTION_PHASE_COAST) ?
                             LCDM_SERVO_V3_PHASE_HOLD : LCDM_SERVO_V3_PHASE_TRACK);
    v_ref_q4 = 0;
  }
  else
#endif
  if (s_lcdm_servo_customer_active != 0U)
  {
    uint32_t elapsed_ms = now_ms - s_lcdm_servo_customer_start_ms;
    uint32_t brake_start_ms = LCDM_SERVO_CUSTOMER_DRIVE_MS;
    uint32_t tail_start_ms = brake_start_ms + LCDM_SERVO_CUSTOMER_BRAKE_MS;
    uint32_t done_ms = tail_start_ms + LCDM_SERVO_CUSTOMER_TAIL_MS;
    uint16_t profile_abs = 0U;
    int8_t profile_dir = s_lcdm_servo_customer_dir;

    if ((elapsed_ms >= (done_ms + LCDM_SERVO_CUSTOMER_COAST_MS)) ||
        (s_lcdm_servo_customer_dir == 0))
    {
      lcdm_servo_customer_profile_clear(0U);
    }
    else
    {
      customer_profile_direct = true;
      s_lcdm_servo_hold_active = 0U;
      ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
      if (elapsed_ms < brake_start_ms)
      {
        profile_abs = LCDM_SERVO_CUSTOMER_DRIVE_DUTY;
        drive_event = LCDM_SERVO_V3_EVENT_DRIVE;
        s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_ACCEL;
        v_ref_q4 = (profile_dir > 0) ? (int32_t)max_vel_q4 : -(int32_t)max_vel_q4;
      }
      else
      {
        profile_dir = (int8_t)-profile_dir;
        profile_abs = (elapsed_ms < tail_start_ms) ?
                      LCDM_SERVO_CUSTOMER_BRAKE_DUTY :
                      LCDM_SERVO_CUSTOMER_TAIL_DUTY;
        profile_abs = LcdmCustomerBrake_ScaleDuty(
            profile_abs, s_lcdm_servo_vel_q4, s_lcdm_servo_customer_dir,
            (uint32_t)max_vel_q4, motion_hold_vel_q4);
        drive_event = (elapsed_ms < tail_start_ms) ?
                      LCDM_SERVO_V3_EVENT_BRAKE :
                      LCDM_SERVO_V3_EVENT_RETURN_DAMP;
        s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_BRAKE;
        v_ref_q4 = 0;
      }
      if (elapsed_ms >= done_ms)
      {
        profile_abs = 0U;
        drive_event = 3U;
        s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_BRAKE;
        v_ref_q4 = 0;
      }
      if (profile_abs > loop_max_duty)
      {
        profile_abs = loop_max_duty;
      }
      duty_calc = (profile_dir > 0) ? (int32_t)profile_abs : -(int32_t)profile_abs;
    }
  }

  if ((!customer_profile_direct) && (!motion_phase_override) && static_lock_mode)
  {
    uint16_t lock_abs = (uint16_t)(lock_min_duty + (abs_error * LCDM_SERVO_V6_LOCK_GAIN));
    if (lock_abs > lock_max_duty)
    {
      lock_abs = lock_max_duty;
    }
    duty_calc = (error >= 0) ? (int32_t)lock_abs : -(int32_t)lock_abs;
    drive_event = LCDM_SERVO_V3_EVENT_LOCK;
    s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_LOCK;
  }
  else if ((!customer_profile_direct) && (!motion_phase_override) && crossed_target && !SERVO_ENABLE_INTERNAL_STEP_TEST)
  {
    uint16_t reverse_abs;
    if ((!cross_moving_away) &&
        (abs_error <= v7_static_lock_band) &&
        (abs_velocity_q4 <= (uint16_t)(brake_high_vel_q4 + 16U)))
    {
      lcdm_servo_enter_hold(control_pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc, feedback, error, 2U);
      return 0;
    }
    reverse_abs = (uint16_t)((abs_error * 3U) + (abs_velocity_q4 / 4U));
    if ((abs_error > v7_static_lock_band) &&
        (reverse_abs < LCDM_SERVO_V3_RETURN_MIN_DUTY))
    {
      reverse_abs = LCDM_SERVO_V3_RETURN_MIN_DUTY;
    }
    if (reverse_abs > LCDM_SERVO_V3_RETURN_MAX_DUTY)
    {
      reverse_abs = LCDM_SERVO_V3_RETURN_MAX_DUTY;
    }
    duty_calc = (error >= 0) ? (int32_t)reverse_abs : -(int32_t)reverse_abs;
    drive_event = LCDM_SERVO_V3_EVENT_CROSS_BRAKE;
    s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_BRAKE;
    ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
  }
  else if ((!customer_profile_direct) && (!motion_phase_override) && v7_need_prebrake)
  {
    uint16_t reverse_abs = (uint16_t)(abs_velocity_q4 + (abs_error / 8U));
    if ((abs_error <= brake_min_band) &&
        (abs_velocity_q4 > (uint16_t)(motion_hold_vel_q4 + 16U)))
    {
      reverse_abs = (uint16_t)(reverse_abs + (abs_velocity_q4 / 2U) + (moving_ff_duty / 2U));
    }
    if (reverse_abs < LCDM_SERVO_V3_RETURN_MIN_DUTY)
    {
      reverse_abs = LCDM_SERVO_V3_RETURN_MIN_DUTY;
    }
    if (reverse_abs > LCDM_SERVO_V3_RETURN_MAX_DUTY)
    {
      reverse_abs = LCDM_SERVO_V3_RETURN_MAX_DUTY;
    }
    duty_calc = (s_lcdm_servo_vel_q4 > 0) ? -(int32_t)reverse_abs : (int32_t)reverse_abs;
    drive_event = LCDM_SERVO_V3_EVENT_BRAKE;
    s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_BRAKE;
    ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
  }
  else if ((!customer_profile_direct) && (!motion_phase_override))
  {
    v_ref_q4 = s_lcdm_servo_traj_vel_q4;
    if (v_ref_q4 > (int32_t)max_vel_q4)
    {
      v_ref_q4 = max_vel_q4;
    }
    else if (v_ref_q4 < -(int32_t)max_vel_q4)
    {
      v_ref_q4 = -(int32_t)max_vel_q4;
    }
    if ((v_ref_q4 > 24) || (v_ref_q4 < -24))
    {
      vel_k_num = Servo_Adaptive_GetVelocityGain((uint16_t)vel_k_num, v_ref_q4 > 0);
      moving_ff_duty = Servo_Adaptive_GetFeedForwardDuty((int16_t)v_ref_q4,
                                                          moving_ff_duty,
                                                          loop_max_duty);
    }
    vel_error_q4 = v_ref_q4 - s_lcdm_servo_vel_q4;
    duty_calc = vel_error_q4 * vel_k_num;
    duty_calc += (int32_t)trajectory_error / (int32_t)LCDM_SERVO_V7_DRIVE_ERR_DIV;
    duty_calc -= ((int32_t)s_lcdm_servo_vel_q4 * (int32_t)brake_vel_gain);
    if (v_ref_q4 > 24)
    {
      duty_calc += moving_ff_duty;
    }
    else if (v_ref_q4 < -24)
    {
      duty_calc -= moving_ff_duty;
    }
    if ((!v7_need_prebrake) && (!crossed_target) && (abs_error > approach_band))
    {
      int32_t floor = (int32_t)lock_min_duty + (int32_t)moving_ff_duty +
                      (int32_t)((abs_error - approach_band) >> 1);
      if (floor > (int32_t)loop_max_duty)
      {
        floor = (int32_t)loop_max_duty;
      }
      if ((error > 0) && (duty_calc < floor))
      {
        duty_calc = floor;
      }
      else if ((error < 0) && (duty_calc > -floor))
      {
        duty_calc = -floor;
      }
    }
    if ((!moving_toward_target) &&
        (abs_error > motion_hold_band) &&
        (abs_velocity_q4 <= brake_min_vel_q4))
    {
      if (ServoStabilityTimer_Update(&s_lcdm_servo_motion_settle_timer,
                                    true, stable_elapsed_ms,
                                    LCDM_SERVO_V7_LOAD_CONFIRM_MS, 4U))
      {
        uint16_t push_abs = (uint16_t)(lock_min_duty + (abs_error * LCDM_SERVO_V6_DRIVE_ERR_GAIN));
        if (push_abs > loop_max_duty)
        {
          push_abs = loop_max_duty;
        }
        duty_calc = (error >= 0) ? (int32_t)push_abs : -(int32_t)push_abs;
        drive_event = LCDM_SERVO_V3_EVENT_LOCK;
        s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_LOCK;
      }
      else
      {
        drive_event = LCDM_SERVO_V3_EVENT_DRIVE;
        s_lcdm_servo_v3_phase = LCDM_SERVO_V3_PHASE_ACCEL;
      }
    }
    else
    {
      ServoStabilityTimer_Reset(&s_lcdm_servo_motion_settle_timer);
      drive_event = (abs_error <= approach_band) ?
                    LCDM_SERVO_V3_EVENT_DECEL :
                    LCDM_SERVO_V3_EVENT_DRIVE;
      s_lcdm_servo_v3_phase = (drive_event == LCDM_SERVO_V3_EVENT_DECEL) ?
                              LCDM_SERVO_V3_PHASE_TRACK :
                              LCDM_SERVO_V3_PHASE_ACCEL;
    }
    s_lcdm_servo_last_motion_error = abs_error;
  }

  if (static_lock_mode && (s_lcdm_servo_v3_phase == LCDM_SERVO_V3_PHASE_LOCK))
  {
    s_lcdm_servo_ref_velocity = 0;
  }
  else
  {
    s_lcdm_servo_ref_velocity = (int16_t)(v_ref_q4 / 16);
  }

  if (duty_calc > (int32_t)loop_max_duty)
  {
    duty_calc = (int32_t)loop_max_duty;
  }
  else if (duty_calc < -(int32_t)loop_max_duty)
  {
    duty_calc = -(int32_t)loop_max_duty;
  }

  /* V10.3: 实测中误差约 257-512 ADC 时仍频繁输出 +/-1000，反复穿越目标。
   * 在目标附近按误差给输出设软上限：0误差附近240，620误差时640；
   * 大误差行程和客户直驱波形保持原输出能力。 */
  if ((!customer_profile_direct) && (!motion_phase_override) &&
      (abs_error < LCDM_SERVO_APPROACH_DUTY_BAND))
  {
    approach_duty_limit = (uint16_t)(LCDM_SERVO_APPROACH_DUTY_MIN +
        (((uint32_t)abs_error *
          (LCDM_SERVO_APPROACH_DUTY_MAX - LCDM_SERVO_APPROACH_DUTY_MIN)) /
         LCDM_SERVO_APPROACH_DUTY_BAND));
    if (approach_duty_limit > loop_max_duty)
    {
      approach_duty_limit = loop_max_duty;
    }
    if (duty_calc > (int32_t)approach_duty_limit)
    {
      duty_calc = (int32_t)approach_duty_limit;
    }
    else if (duty_calc < -(int32_t)approach_duty_limit)
    {
      duty_calc = -(int32_t)approach_duty_limit;
    }
  }

  duty = (int16_t)duty_calc;

  s_lcdm_servo_move_dir = (error > 0) ? 1 : ((error < 0) ? -1 : 0);
  s_lcdm_servo_hold_active = 0U;

  if (s_lcdm_driver_params[0].value != 0)
  {
    duty = (int16_t)-duty;
  }

#if SERVO_ENABLE_INTERNAL_STEP_TEST
  {
    uint32_t test_elapsed = (uint32_t)(now_ms - s_lcdm_runtime_pwm_start_ms);
    if ((test_elapsed >= 30000U) && (test_elapsed < LCDM_SERVO_R01_STEP_END_MS) &&
        (control_pulse_us != LCDM_SERVO_INTERNAL_TEST_CENTER_US))
    {
      uint16_t test_abs_duty = (uint16_t)(16U + (abs_error * 8U));
      if (test_abs_duty > LCDM_SERVO_INTERNAL_TEST_MAX_DUTY)
      {
        test_abs_duty = LCDM_SERVO_INTERNAL_TEST_MAX_DUTY;
      }
      if (abs_error <= 2U)
      {
        duty = 0;
      }
      else
      {
        duty = (error > 0) ? (int16_t)test_abs_duty : (int16_t)-(int16_t)test_abs_duty;
        if (s_lcdm_driver_params[0].value != 0)
        {
          duty = (int16_t)-duty;
        }
#if SERVO_R01_TEST_DUTY_INVERT
        /* R8 observed feedback moving opposite a positive target error; probe corrected polarity. */
        duty = (int16_t)-duty;
#endif
      }
    }
    else
    {
      duty = 0;
    }
  }
#endif

  if (!customer_profile_direct)
  {
    LcdmOutputGuardState guard_state = {
      s_lcdm_servo_output_dir,
      s_lcdm_servo_reverse_dead_until_ms,
      s_lcdm_servo_reverse_dead_active
    };
    int16_t guarded_duty = 0;
    uint16_t slew_per_ms = lcdm_param_u16(s_lcdm_reg_params,
                                           LCDM_REG_PARAM_SLEW,
                                           LCDM_SERVO_OUT_SLEW);
    LcdmOutputGuardResult guard_result = LcdmOutputGuard_Apply(
        &guard_state, now_ms, duty, s_lcdm_servo_current_duty,
        LCDM_SERVO_REVERSE_DEAD_MS, LCDM_SERVO_REVERSE_MIN_DUTY,
        slew_per_ms, slew_elapsed_ms, &guarded_duty);
    s_lcdm_servo_output_dir = guard_state.output_dir;
    s_lcdm_servo_reverse_dead_until_ms = guard_state.reverse_dead_until_ms;
    s_lcdm_servo_reverse_dead_active = guard_state.reverse_dead_active;

    if (guard_result != LCDM_OUTPUT_GUARD_READY)
    {
      HBridge_Coast();
      s_lcdm_servo_current_duty = 0;
      s_lcdm_servo_ref_velocity = 0;
      s_lcdm_servo_current_state = LCDM_SERVO_STATE_BRAKE;
      lcdm_servo_curve_publish(control_pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc,
                               feedback, error, 0, 3U);
      return 0;
    }
    duty = guarded_duty;
  }
  else
  {
    lcdm_servo_clear_output_guard();
  }
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  if (duty > LCDM_SERVO_INTERNAL_TEST_MAX_DUTY)
  {
    duty = LCDM_SERVO_INTERNAL_TEST_MAX_DUTY;
  }
  else if (duty < -LCDM_SERVO_INTERNAL_TEST_MAX_DUTY)
  {
    duty = -LCDM_SERVO_INTERNAL_TEST_MAX_DUTY;
  }
#endif
  if (motion_phase_post_hold)
  {
    int16_t post_hold_cap = (int16_t)SERVO_LCDM_MOTION_PHASE_MAX_DUTY_PERMILLE;
    if (duty > post_hold_cap) duty = post_hold_cap;
    else if (duty < -post_hold_cap) duty = (int16_t)-post_hold_cap;
  }
  if (duty == 0)
  {
#if SERVO_ENABLE_INTERNAL_STEP_TEST && SERVO_ADC_SUBSAMPLE_DIAGNOSTIC && \
    !SERVO_R01_PRODUCTION_LOOP_TEST
    lcdm_r01_stage_record(control_pulse_us, raw_adc, feedback, 0);
#endif
    return lcdm_servo_stop_publish(control_pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc,
                                   feedback, error, LCDM_SERVO_STATE_BRAKE,
                                   (drive_event == LCDM_SERVO_V3_EVENT_BRAKE) ? drive_event : 3U,
                                   true);
  }

#if !SERVO_HBRIDGE_FORCE_COAST && !SERVO_ENABLE_INTERNAL_STEP_TEST
  if ((!customer_profile_direct) &&
      lcdm_servo_reverse_alarm_update(s_lcdm_servo_cmd_target_adc, feedback, error, duty))
  {
    return lcdm_servo_stop_publish(control_pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc,
                                   feedback, error, LCDM_SERVO_STATE_DIR_ALARM, 8U, false);
  }
#endif

#if SERVO_ENABLE_INTERNAL_STEP_TEST
  if (duty != 0)
  {
    uint16_t abs_request = (duty < 0) ? (uint16_t)(-duty) : (uint16_t)duty;
    uint16_t vdd = ADC_Feedback_GetVddMv();
    g_r01_diag_nonzero_request_count++;
    g_r01_diag_last_request_duty = duty;
    if (abs_request > g_r01_diag_max_abs_request_duty)
    {
      g_r01_diag_max_abs_request_duty = abs_request;
    }
    if (feedback < g_r01_diag_min_feedback_when_request)
    {
      g_r01_diag_min_feedback_when_request = feedback;
    }
    if (feedback > g_r01_diag_max_feedback_when_request)
    {
      g_r01_diag_max_feedback_when_request = feedback;
    }
    if ((vdd > 0U) && (vdd < g_r01_diag_min_vdd_when_request))
    {
      g_r01_diag_min_vdd_when_request = vdd;
    }
    if (vdd > g_r01_diag_max_vdd_when_request)
    {
      g_r01_diag_max_vdd_when_request = vdd;
    }
  }
#endif
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  if ((motion_phase_override || motion_phase_post_hold) && (duty != 0))
  {
    /* Fixed absolute cutoff: repeated loop calls must not extend the window. */
    HBridge_SetHardCoastDeadline(s_lcdm_servo_customer_start_ms +
                                 SERVO_LCDM_MOTION_PHASE_TIMEOUT_MS);
  }
#endif
  HBridge_SetSignedDuty(duty);
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  g_lcdm_motion_phase_final_duty = HBridge_GetDuty();
  if (g_lcdm_motion_phase_active_loops != 0U)
  {
    if (g_lcdm_motion_phase_final_duty < g_lcdm_motion_phase_final_min)
      g_lcdm_motion_phase_final_min = g_lcdm_motion_phase_final_duty;
    if (g_lcdm_motion_phase_final_duty > g_lcdm_motion_phase_final_max)
      g_lcdm_motion_phase_final_max = g_lcdm_motion_phase_final_duty;
  }
  lcdm_motion_phase_trace_sample(now_ms, raw_adc, feedback,
      s_lcdm_servo_vel_q4, g_lcdm_motion_phase_requested_duty,
      g_lcdm_motion_phase_final_duty, s_lcdm_motion_phase);
#endif
#if SERVO_ENABLE_INTERNAL_STEP_TEST && SERVO_ADC_SUBSAMPLE_DIAGNOSTIC && \
    !SERVO_R01_PRODUCTION_LOOP_TEST
  lcdm_r01_stage_record(control_pulse_us, raw_adc, feedback, HBridge_GetDuty());
#endif
#if SERVO_ENABLE_INTERNAL_STEP_TEST && !SERVO_HBRIDGE_FORCE_COAST
  if (duty != 0)
  {
    s_lcdm_internal_drive_started = 1U;
  }
#endif
  s_lcdm_servo_current_duty = duty;
  s_lcdm_servo_output_dir = lcdm_servo_duty_dir(duty);
  s_lcdm_servo_reverse_dead_active = 0U;
  s_lcdm_servo_current_state = LCDM_SERVO_STATE_DRIVE;
  lcdm_servo_curve_publish(control_pulse_us, raw_adc, s_lcdm_servo_cmd_target_adc, feedback, error, duty, drive_event);
  return duty;
}

static void lcdm_draw_p50(uint16_t step)
{
  (void)step;

  lcdm_page_base("P50" LCDM_SERVO_FW_TAG, lcdm_input_mode_text());
  lcdm_row(0U, "P", "-- us", LCDM_COLOR_BLUE);
  lcdm_row(1U, "T", "--", LCDM_COLOR_BLUE);
  lcdm_row(2U, "A", "--", LCDM_COLOR_BLUE);
  lcdm_row(3U, "E", "--", LCDM_COLOR_RED);
#if SERVO_R01_EXPLICIT_ARM
  s_lcdm_last_r01_display_stage = 0xFFU;
  lcdm_row(4U, "R01", "WAIT", LCDM_COLOR_YELLOW);
#else
  lcdm_row(4U, "H", "W", LCDM_COLOR_RED);
#endif
  lcdm_footer("M", "IN", "4");
}

static void lcdm_wait_1ms_with_heartbeat(void)
{
  static uint16_t phase;

  phase++;
  if (phase >= 500U)
  {
    phase = 0U;
  }

  if (phase < 35U)
  {
    GPIOA->BRR = GPIO_PIN_5;
  }
  else
  {
    GPIOA->BSRR = GPIO_PIN_5;
  }
  wait_systick_ticks(SystemCoreClock / 1000U);
}

static bool lcdm_read_touch(LcdmRuntimeTouch *touch, uint16_t wait_ms)
{
#if SERVO_TJC_RX_ENABLE
  for (uint16_t ms = 0U; ms < wait_ms; ms++)
  {
    uint8_t byte;
    while (pb2_tjc_read_byte(&byte, 1U))
    {
      if (s_lcdm_touch_index == 0U)
      {
        if (byte != 0x67U)
        {
          continue;
        }
        s_lcdm_touch_frame[s_lcdm_touch_index++] = byte;
        continue;
      }

      s_lcdm_touch_frame[s_lcdm_touch_index++] = byte;
      if (s_lcdm_touch_index >= sizeof(s_lcdm_touch_frame))
      {
        s_lcdm_touch_index = 0U;
        if ((s_lcdm_touch_frame[0] == 0x67U) &&
            (s_lcdm_touch_frame[6] == 0xFFU) &&
            (s_lcdm_touch_frame[7] == 0xFFU) &&
            (s_lcdm_touch_frame[8] == 0xFFU))
        {
          touch->x = (uint16_t)(((uint16_t)s_lcdm_touch_frame[1] << 8) | s_lcdm_touch_frame[2]);
          touch->y = (uint16_t)(((uint16_t)s_lcdm_touch_frame[3] << 8) | s_lcdm_touch_frame[4]);
          touch->event = s_lcdm_touch_frame[5];
          return true;
        }
      }
    }
    lcdm_wait_1ms_with_heartbeat();
  }

  return false;
#else
  (void)touch;
  (void)wait_ms;
  return false;
#endif
}

static int8_t lcdm_menu_row_from_xy(uint16_t x, uint16_t y, uint8_t max_items)
{
  uint16_t adjusted_y;
  int16_t grid_row;
  uint8_t grid_col;
  int16_t item;

  if (((uint16_t)(y + LCDM_TOUCH_Y_SLOP) < LCDM_MENU_GRID_Y) || (y >= LCDM_FOOTER_TOUCH_Y))
  {
    return -1;
  }

  adjusted_y = y;
  if (adjusted_y < LCDM_MENU_GRID_Y)
  {
    adjusted_y = LCDM_MENU_GRID_Y;
  }

  grid_row = (int16_t)((adjusted_y - LCDM_MENU_GRID_Y) / LCDM_MENU_ROW_STEP);
  if ((grid_row < 0) || (grid_row >= (int16_t)LCDM_MENU_ROWS))
  {
    return -1;
  }

  grid_col = (x < (LCDM_W / 2U)) ? 0U : 1U;
  item = (int16_t)(((uint16_t)grid_col * LCDM_MENU_ROWS) + (uint16_t)grid_row);
  if ((item < 0) || (item >= (int16_t)max_items))
  {
    return -1;
  }
  return (int8_t)item;
}

static int8_t lcdm_row_from_y(uint16_t y, uint8_t max_rows)
{
  uint16_t adjusted_y;
  int16_t row;

  if (((uint16_t)(y + LCDM_TOUCH_Y_SLOP) < LCDM_ROW_Y) || (y >= LCDM_FOOTER_TOUCH_Y))
  {
    return -1;
  }

  adjusted_y = y;
  if (adjusted_y < LCDM_ROW_Y)
  {
    adjusted_y = LCDM_ROW_Y;
  }

  row = (int16_t)((adjusted_y - LCDM_ROW_Y) / LCDM_ROW_STEP);
  if ((row < 0) || (row >= (int16_t)max_rows))
  {
    return -1;
  }
  return (int8_t)row;
}

static void lcdm_update_pwm_live_values(void)
{
  char text[32];
#if SERVO_ENABLE_INTERNAL_STEP_TEST
  PWM_InputSample sample = {0};
  lcdm_internal_step_test_sample(&sample);
#else
  PWM_InputSample sample = PWM_Input_GetSample();
  bool internal_source = lcdm_pwm_runtime_internal_enabled();
  if (internal_source)
  {
    lcdm_runtime_pwm_test_sample(&sample);
  }
#endif
  bool fresh = lcdm_pwm_sample_is_fresh(&sample);
  bool has_edge = (sample.edge_count != 0UL);
  LcdmPwmRangeState range_state = fresh ? lcdm_pwm_range_state(sample.pulse_us) : LCDM_PWM_RANGE_IN;
  bool range_lock = (s_lcdm_startup_params[LCDM_STARTUP_PARAM_RANGE_MODE].value == LCDM_SERVO_RANGE_LOCK);
  bool show_target = fresh && ((range_state == LCDM_PWM_RANGE_IN) || range_lock);
  uint16_t pwm_window =
#if SERVO_ENABLE_INTERNAL_STEP_TEST
    0U;
#else
    internal_source ? 0U : PWM_Input_TakeRawWindowUs();
#endif
  uint16_t feedback_adc = (s_lcdm_servo_filter_seeded != 0U) ?
                          s_lcdm_servo_filtered_feedback_adc :
                          ADC_Feedback_GetFiltered();
  uint16_t raw_adc = ADC_Feedback_GetRaw();
  uint16_t adc_window = lcdm_servo_adc_window_take();
#if SERVO_R01_EXPLICIT_ARM
  /* Show the generated diagnostic command directly, not the controller's latched value. */
  uint16_t target_pulse_us = sample.pulse_us;
#else
  uint16_t target_pulse_us = (s_lcdm_servo_last_control_pulse_us != 0xFFFFU) ?
                             s_lcdm_servo_last_control_pulse_us :
                             sample.pulse_us;
#endif
  uint16_t target_mv = show_target ? lcdm_pwm_to_target_mv(target_pulse_us) : 0U;
  uint16_t target_adc = show_target ? lcdm_pwm_to_target_adc(target_pulse_us) : 0U;
  int16_t error_adc = show_target ? (int16_t)((int32_t)target_adc - (int32_t)feedback_adc) : 0;
  int16_t duty = s_lcdm_servo_current_duty;
  int16_t adc_velocity = s_lcdm_servo_current_velocity;
  uint8_t event = g_servo_curve_frame.event;
  int8_t direction = (duty > 0) ? 1 : ((duty < 0) ? -1 : 0);
  uint16_t abs_duty = (duty < 0) ? (uint16_t)(-duty) : (uint16_t)duty;
  uint8_t state_code;

  if (has_edge &&
      ((target_pulse_us != s_lcdm_last_pwm_control_us) ||
       (sample.raw_pulse_us != s_lcdm_last_pwm_pulse_us) ||
       (sample.period_us != s_lcdm_last_pwm_period_us) ||
       (pwm_window != s_lcdm_last_servo_pwm_window)))
  {
    (void)lcdm_snprintf(text, sizeof(text), "%u %u %u",
                   target_pulse_us,
                   sample.raw_pulse_us,
                   pwm_window);
    lcdm_value_cell(0U, text, LCDM_COLOR_BLUE);
    s_lcdm_last_pwm_control_us = target_pulse_us;
    s_lcdm_last_pwm_pulse_us = sample.raw_pulse_us;
    s_lcdm_last_pwm_period_us = sample.period_us;
    s_lcdm_last_servo_pwm_window = pwm_window;
  }

  if (show_target &&
      ((target_mv != s_lcdm_last_servo_target_mv) || (target_adc != s_lcdm_last_servo_target_adc)))
  {
    (void)lcdm_snprintf(text, sizeof(text), "%u %u", target_adc, target_mv);
    lcdm_value_cell(1U, text, LCDM_COLOR_BLUE);
    s_lcdm_last_servo_target_mv = target_mv;
    s_lcdm_last_servo_target_adc = target_adc;
  }
  else if (!show_target && (s_lcdm_last_servo_target_adc != 0xFFFEU))
  {
    lcdm_value_cell(1U, "--", LCDM_COLOR_RED);
    s_lcdm_last_servo_target_adc = 0xFFFEU;
    s_lcdm_last_servo_target_mv = 0xFFFEU;
  }

  if ((feedback_adc != s_lcdm_last_servo_feedback_adc) ||
      (adc_window != s_lcdm_last_servo_adc_window))
  {
    (void)lcdm_snprintf(text, sizeof(text), "%u %u %u", raw_adc, feedback_adc, adc_window);
    lcdm_value_cell(2U, text, LCDM_COLOR_BLUE);
    s_lcdm_last_servo_feedback_adc = feedback_adc;
    s_lcdm_last_servo_adc_window = adc_window;
  }

  if (show_target &&
      ((error_adc != s_lcdm_last_servo_error_adc) ||
       (s_lcdm_servo_overshoot_adc != s_lcdm_last_servo_overshoot_adc)))
  {
    (void)lcdm_snprintf(text, sizeof(text), "%d %u", error_adc, s_lcdm_servo_overshoot_adc);
    lcdm_value_cell(3U, text, (error_adc < 0) ? LCDM_COLOR_RED : LCDM_COLOR_BLUE);
    s_lcdm_last_servo_error_adc = error_adc;
    s_lcdm_last_servo_overshoot_adc = s_lcdm_servo_overshoot_adc;
  }
  else if (!show_target && (s_lcdm_last_servo_error_adc != 32766))
  {
    lcdm_value_cell(3U, "--", LCDM_COLOR_RED);
    s_lcdm_last_servo_error_adc = 32766;
    s_lcdm_last_servo_overshoot_adc = 0xFFFFU;
  }

  if (direction != s_lcdm_last_pwm_direction)
  {
    s_lcdm_last_pwm_direction = direction;
    s_lcdm_last_pwm_duty = 32767;
  }

  if (fresh)
  {
    state_code = s_lcdm_servo_current_state;
    if ((range_state == LCDM_PWM_RANGE_LOW) && range_lock &&
        (state_code != LCDM_SERVO_STATE_DIR_ALARM) &&
        (state_code != LCDM_SERVO_STATE_ADC_LOST) &&
        (state_code != LCDM_SERVO_STATE_VDD_LOW))
    {
      state_code = LCDM_SERVO_STATE_LOW_LIMIT;
    }
    else if ((range_state == LCDM_PWM_RANGE_HIGH) && range_lock &&
             (state_code != LCDM_SERVO_STATE_DIR_ALARM) &&
             (state_code != LCDM_SERVO_STATE_ADC_LOST) &&
             (state_code != LCDM_SERVO_STATE_VDD_LOW))
    {
      state_code = LCDM_SERVO_STATE_HIGH_LIMIT;
    }
  }
  else
  {
    state_code = has_edge ? LCDM_SERVO_STATE_BAD : LCDM_SERVO_STATE_NO_PWM;
  }

#if SERVO_R01_EXPLICIT_ARM
  {
    uint8_t stage;
    const char *stage_text;
    uint32_t test_elapsed = (uint32_t)(HAL_GetTick() - s_lcdm_runtime_pwm_start_ms);
    if (g_r01_active_test_arm_request == 0U)
    {
      stage = 0U;
      stage_text = "WAIT";
    }
    else if ((g_r01_active_test_arm_request != 1U) ||
             (s_lcdm_internal_active_started == 0U))
    {
      stage = 1U;
      stage_text = "ARMED";
    }
    else if (test_elapsed < LCDM_SERVO_R01_STEP_END_MS)
    {
      uint8_t step_index = (uint8_t)((test_elapsed - 30000U) / 1000U);
      stage = ((step_index & 1U) == 0U) ? 2U : 3U;
      stage_text = ((step_index & 1U) == 0U) ? "+10us" : "CENTER";
    }
    else if (test_elapsed < LCDM_SERVO_R01_COAST_MS)
    {
      stage = 3U;
      stage_text = "CENTER";
    }
    else
    {
      stage = 4U;
      stage_text = "COAST";
    }
    int16_t bridge_duty = HBridge_GetDuty();
    if ((stage != s_lcdm_last_r01_display_stage) ||
        (bridge_duty != s_lcdm_last_r01_display_duty))
    {
      (void)lcdm_snprintf(text, sizeof(text), "%s D%d", stage_text, bridge_duty);
      lcdm_value_cell(4U, text,
                      (bridge_duty != 0) ? LCDM_COLOR_GREEN :
                      ((stage == 4U) ? LCDM_COLOR_RED : LCDM_COLOR_YELLOW));
      s_lcdm_last_r01_display_stage = stage;
      s_lcdm_last_r01_display_duty = bridge_duty;
    }
  }
#else
  if ((state_code != s_lcdm_last_pwm_state) ||
      (duty != s_lcdm_last_pwm_duty) ||
      (adc_velocity != s_lcdm_last_servo_velocity) ||
      (event != s_lcdm_last_servo_event))
  {
    const char *state_text;
    switch (state_code)
    {
      case LCDM_SERVO_STATE_HOLD:
        state_text = "H";
        break;
	      case LCDM_SERVO_STATE_DRIVE:
	        state_text = (event == LCDM_SERVO_V3_EVENT_LOCK) ? "S" : ((direction > 0) ? "+" : "-");
	        break;
      case LCDM_SERVO_STATE_BRAKE:
        state_text = "B";
        break;
      case LCDM_SERVO_STATE_BAD:
        state_text = "X";
        break;
      case LCDM_SERVO_STATE_DIR_ALARM:
        state_text = "A";
        break;
      case LCDM_SERVO_STATE_LOW_LIMIT:
        state_text = "LO";
        break;
      case LCDM_SERVO_STATE_HIGH_LIMIT:
        state_text = "HI";
        break;
      case LCDM_SERVO_STATE_RANGE_OFF:
        state_text = "R";
        break;
      case LCDM_SERVO_STATE_ADC_LOST:
        state_text = "AD";
        break;
      case LCDM_SERVO_STATE_STARTUP_LOCK:
        state_text = "CAL";
        break;
      case LCDM_SERVO_STATE_VDD_LOW:
        state_text = "VD";
        break;
      default:
        state_text = has_edge ? "ST" : "N";
        break;
    }
    if ((state_code == LCDM_SERVO_STATE_DRIVE) ||
        (state_code == LCDM_SERVO_STATE_LOW_LIMIT) ||
        (state_code == LCDM_SERVO_STATE_HIGH_LIMIT))
    {
      (void)lcdm_snprintf(text, sizeof(text), "%s%u %d", state_text, abs_duty, adc_velocity);
    }
    else
    {
      (void)lcdm_snprintf(text, sizeof(text), "%s %d", state_text, adc_velocity);
    }
    lcdm_value_cell(4U, text, (state_code == LCDM_SERVO_STATE_DRIVE) ? LCDM_COLOR_BLUE : LCDM_COLOR_RED);
    s_lcdm_last_pwm_state = state_code;
    s_lcdm_last_pwm_duty = duty;
    s_lcdm_last_servo_velocity = adc_velocity;
    s_lcdm_last_servo_event = event;
  }
#endif
}

static bool lcdm_runtime_param_table(LcdmRuntimePage page, LcdmRuntimeParam **params, uint8_t *count)
{
  switch (page)
  {
    case LCDM_PAGE_CAL:
      *params = s_lcdm_cal_params;
      *count = (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_cal_params);
      return true;

    case LCDM_PAGE_STEP:
      *params = s_lcdm_step_params;
      *count = (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_step_params);
      return true;

    case LCDM_PAGE_REG:
      *params = s_lcdm_reg_params;
      *count = (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_reg_params);
      return true;

    case LCDM_PAGE_DRIVER:
      *params = s_lcdm_driver_params;
      *count = (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_driver_params);
      return true;

    case LCDM_PAGE_TEMPLATE:
      *params = s_lcdm_template_params;
      *count = (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_template_params);
      return true;

    default:
      return false;
  }
}

static void lcdm_runtime_redraw_param_rows(LcdmRuntimeParam *params,
                                           uint8_t count,
                                           uint8_t previous_selected,
                                           uint8_t selected)
{
  lcdm_page_batch_begin();
  if ((previous_selected != selected) && (previous_selected < count))
  {
    lcdm_param_row(previous_selected, &params[previous_selected], false);
  }
  if (selected < count)
  {
    lcdm_param_row(selected, &params[selected], true);
  }
  lcdm_page_batch_end();
}

static void lcdm_runtime_draw_page(const LcdmRuntimeState *state)
{
  lcdm_page_batch_begin();
  switch (state->page)
  {
    case LCDM_PAGE_MENU:
      lcdm_draw_p01();
      break;

    case LCDM_PAGE_CAL:
      lcdm_draw_param_page("P20",
                           "CAL",
                           s_lcdm_cal_params,
                           (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_cal_params),
                           state->selected);
      break;

    case LCDM_PAGE_STEP:
      lcdm_draw_param_page("P31",
                           "BRK",
                           s_lcdm_step_params,
                           (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_step_params),
                           state->selected);
      break;

    case LCDM_PAGE_REG:
      lcdm_draw_param_page("P30",
                           "TUN",
                           s_lcdm_reg_params,
                           (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_reg_params),
                           state->selected);
      break;

    case LCDM_PAGE_DRIVER:
      lcdm_draw_param_page("P40",
                           "HBR",
                           s_lcdm_driver_params,
                           (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_driver_params),
                           state->selected);
      break;

    case LCDM_PAGE_TEMPLATE:
      lcdm_draw_param_page("P70",
                           "HLD",
                           s_lcdm_template_params,
                           (uint8_t)LCDM_ARRAY_COUNT(s_lcdm_template_params),
                           state->selected);
      break;

    case LCDM_PAGE_DIAG:
    default:
      lcdm_draw_p50(state->monitor_step);
      break;
  }
  lcdm_page_batch_end();
  pa7_tjc_write_cmd("sendxy=1");
  pb2_tjc_drain_rx();
}

static bool lcdm_runtime_handle_touch(LcdmRuntimeState *state, const LcdmRuntimeTouch *touch)
{
  bool is_press = (touch->event == 1U);
  LcdmRuntimeParam *params = NULL;
  uint8_t count = 0U;
  int8_t row;

  if (!is_press)
  {
    return false;
  }

  state->touch_count++;
  state->last_x = touch->x;
  state->last_y = touch->y;

  if (state->page == LCDM_PAGE_DIAG)
  {
    if (touch->y >= LCDM_FOOTER_TOUCH_Y)
    {
      if (touch->x < LCDM_FOOTER_SEG_W)
      {
        state->page = LCDM_PAGE_MENU;
      }
      else if (touch->x < (LCDM_FOOTER_SEG_W * 2U))
      {
        s_lcdm_pwm_source = (s_lcdm_pwm_source == LCDM_PWM_SOURCE_EXTERNAL) ?
                            LCDM_PWM_SOURCE_INTERNAL :
                            LCDM_PWM_SOURCE_EXTERNAL;
        lcdm_reset_pwm_live_cache();
      }
      else
      {
        state->page = LCDM_PAGE_DRIVER;
      }
      state->selected = 0U;
      return true;
    }
    return false;
  }

  if (state->page == LCDM_PAGE_MENU)
  {
    if (touch->y >= LCDM_FOOTER_TOUCH_Y)
    {
      state->page = LCDM_PAGE_DIAG;
      state->selected = 0U;
      return true;
    }

    row = lcdm_menu_row_from_xy(touch->x, touch->y, LCDM_MENU_VISIBLE_COUNT);
    if (row < 0)
    {
      return false;
    }

    switch ((uint8_t)row)
    {
      case 1U:
        state->page = LCDM_PAGE_STEP;
        break;
      case 3U:
        state->page = LCDM_PAGE_REG;
        break;
      case 4U:
        state->page = LCDM_PAGE_DRIVER;
        break;
      case 5U:
        state->page = LCDM_PAGE_DIAG;
        break;
      case 2U:
        state->page = LCDM_PAGE_CAL;
        break;
      case 7U:
        state->page = LCDM_PAGE_TEMPLATE;
        break;
      default:
        return false;
    }
    state->selected = 0U;
    return true;
  }

  if (lcdm_runtime_param_table(state->page, &params, &count))
  {
    uint8_t previous_selected = state->selected;

    if (touch->y >= LCDM_FOOTER_TOUCH_Y)
    {
      if (touch->x < LCDM_FOOTER_SEG_W)
      {
        lcdm_adjust_param(params, count, state->selected, -1);
        lcdm_runtime_redraw_param_rows(params, count, previous_selected, state->selected);
        return false;
      }
      else if (touch->x < (LCDM_FOOTER_SEG_W * 2U))
      {
        state->page = LCDM_PAGE_MENU;
        state->selected = 0U;
        return true;
      }
      else
      {
        lcdm_adjust_param(params, count, state->selected, 1);
        lcdm_runtime_redraw_param_rows(params, count, previous_selected, state->selected);
        return false;
      }
    }

    row = lcdm_row_from_y(touch->y, (count < LCDM_VISIBLE_ROWS) ? count : LCDM_VISIBLE_ROWS);
    if (row >= 0)
    {
      state->selected = (uint8_t)row;
      if (touch->x < LCDM_FOOTER_SEG_W)
      {
        lcdm_adjust_param(params, count, state->selected, -1);
      }
      else if (touch->x > (LCDM_FOOTER_SEG_W * 2U))
      {
        lcdm_adjust_param(params, count, state->selected, 1);
      }
      lcdm_runtime_redraw_param_rows(params, count, previous_selected, state->selected);
      return false;
    }
  }

  return false;
}

#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
static void lcdm_motion_phase_test_update_display(void)
{
  static uint16_t previous_pulse = 0xFFFFU;
  static uint16_t previous_target = 0xFFFFU;
  static uint16_t previous_feedback = 0xFFFFU;
  static int16_t previous_error = INT16_MAX;
  static int16_t previous_duty = INT16_MIN;
  static uint8_t previous_phase = 0xFFU;
  static uint8_t previous_armed = 0xFFU;
  PWM_InputSample sample = PWM_Input_GetSample();
  uint16_t pulse_us = sample.pulse_us;
  uint16_t target_adc = s_lcdm_servo_cmd_target_adc;
  uint16_t feedback_adc = s_lcdm_servo_filtered_feedback_adc;
  int16_t error_adc = (int16_t)((int32_t)target_adc - feedback_adc);
  int16_t duty = s_lcdm_servo_current_duty;
  char text[24];

  if ((pulse_us != previous_pulse) && (sample.edge_count != 0U))
  {
    (void)lcdm_snprintf(text, sizeof(text), "%u us", pulse_us);
    lcdm_value_cell(0U, text, LCDM_COLOR_BLUE);
    previous_pulse = pulse_us;
  }
  if (target_adc != previous_target)
  {
    (void)lcdm_snprintf(text, sizeof(text), "%u", target_adc);
    lcdm_value_cell(1U, text, LCDM_COLOR_BLUE);
    previous_target = target_adc;
  }
  if (feedback_adc != previous_feedback)
  {
    (void)lcdm_snprintf(text, sizeof(text), "%u", feedback_adc);
    lcdm_value_cell(2U, text, LCDM_COLOR_BLUE);
    previous_feedback = feedback_adc;
  }
  if (error_adc != previous_error)
  {
    (void)lcdm_snprintf(text, sizeof(text), "%d", error_adc);
    lcdm_value_cell(3U, text, LCDM_COLOR_RED);
    previous_error = error_adc;
  }
  if ((duty != previous_duty) ||
      (previous_phase != (uint8_t)s_lcdm_motion_phase) ||
      (previous_armed != s_lcdm_motion_phase_armed))
  {
    (void)lcdm_snprintf(text, sizeof(text), "%c%u P%u A%u",
                        (duty < 0) ? '-' : '+',
                        (unsigned)((duty < 0) ? -duty : duty),
                        (unsigned)s_lcdm_motion_phase,
                        (unsigned)s_lcdm_motion_phase_armed);
    lcdm_value_cell(4U, text, LCDM_COLOR_YELLOW);
    previous_duty = duty;
    previous_phase = (uint8_t)s_lcdm_motion_phase;
    previous_armed = s_lcdm_motion_phase_armed;
  }
}
#endif

static void run_lcdm_runtime_ui_test(void)
{
#if SERVO_ENABLE_LCDM_MOTION_PHASE_TEST
  uint32_t last_display_ms = 0U;

  Board_Init();
  Servo_Params_Init();
  app_model_store_init_context();
  Servo_Adaptive_Init();
  g_servo_model_record_valid = Servo_ModelStore_IsValid() ? 1U : 0U;
  ADC_Feedback_Init();
  PWM_Input_Init();
  HBridge_Init();
  HBridge_SetFrequency(1000U);
  Board_MotorTimerInit();
  lcdm_reset_pwm_live_cache();
  s_lcdm_runtime_last_motor_ms = HAL_GetTick();
  s_lcdm_runtime_control_ready = true;
  pa7_tjc_delay_ms_with_led(500U);
  pa7_tjc_force_default_baud();
  pa7_tjc_runtime_init_display();
  lcdm_page_batch_begin();
  lcdm_draw_p50(0U);
  lcdm_page_batch_end();

  while (1)
  {
    uint32_t now_ms;
    lcdm_runtime_service_motor_control(R04_SERVICE_CONTEXT_MAIN);
    now_ms = HAL_GetTick();
    if ((s_lcdm_motion_phase_armed == 0U) &&
        (s_lcdm_servo_customer_active == 0U) &&
        ((uint32_t)(now_ms - last_display_ms) >= 150U))
    {
      last_display_ms = now_ms;
      lcdm_motion_phase_test_update_display();
    }
    Board_StatusHeartbeat();
  }
#else
  uint32_t last_pwm_update_ms = 0U;
#if SERVO_R04_UI_REDRAW_STRESS
  uint32_t last_r04_redraw_ms = 0U;
#endif
  LcdmRuntimeState state = {0};

  Board_Init();
  Servo_Params_Init();
  app_model_store_init_context();
  Servo_Adaptive_Init();
  g_servo_model_record_valid = Servo_ModelStore_IsValid() ? 1U : 0U;
  ADC_Feedback_Init();
#if !SERVO_ENABLE_INTERNAL_STEP_TEST || SERVO_R01_EXTERNAL_INPUT_TEST
  PWM_Input_Init();
#endif
  HBridge_Init();
  HBridge_SetFrequency(1000U);
  Board_MotorTimerInit();
#if SERVO_TJC_SOFT_TX
  pa7_tjc_soft_tx_init();
#endif
  lcdm_reset_pwm_live_cache();
  s_lcdm_runtime_last_motor_ms = HAL_GetTick();
  s_lcdm_runtime_control_ready = true;
  pa7_tjc_delay_ms_with_led(500U);
  pa7_tjc_force_default_baud();
  pa7_tjc_runtime_init_display();
  state.page = LCDM_PAGE_DIAG;
  state.selected = 0U;
  state.menu_pressed_row = LCDM_MENU_ROW_NONE;
  (void)lcdm_snprintf(state.status, sizeof(state.status), "%s", lcdm_input_mode_text());
  lcdm_runtime_draw_page(&state);
#if SERVO_R04_UI_REDRAW_STRESS
  last_r04_redraw_ms = HAL_GetTick();
#endif

	  while (1)
	  {
	    LcdmRuntimeTouch touch;
	    if (lcdm_read_touch(&touch, 1U))
	    {
        if (lcdm_runtime_handle_touch(&state, &touch))
        {
          lcdm_runtime_draw_page(&state);
        }
        lcdm_runtime_service_motor_control(R04_SERVICE_CONTEXT_TOUCH);
        Board_StatusHeartbeat();
	      continue;
	    }

      uint32_t now_ms = HAL_GetTick();
      lcdm_runtime_service_motor_control(R04_SERVICE_CONTEXT_MAIN);
#if SERVO_R04_UI_REDRAW_STRESS
      if ((uint32_t)(now_ms - last_r04_redraw_ms) >= 250U)
      {
        last_r04_redraw_ms = now_ms;
        lcdm_runtime_draw_page(&state);
      }
#endif
      if ((state.page == LCDM_PAGE_DIAG) &&
          ((uint32_t)(now_ms - last_pwm_update_ms) >= 150U))
      {
        lcdm_update_pwm_live_values();
        last_pwm_update_ms = now_ms;
      }
      Board_StatusHeartbeat();
  }
#endif
}
#endif

#endif

#if SERVO_ENABLE_HBRIDGE_IO_TEST
#ifndef SERVO_IO_TEST_ENABLE_GPIOB
#define SERVO_IO_TEST_ENABLE_GPIOB 0
#endif

#ifndef SERVO_HBRIDGE_IO_TEST_MAX_DUTY
#define SERVO_HBRIDGE_IO_TEST_MAX_DUTY 300U
#endif

#ifndef SERVO_HBRIDGE_IO_TEST_STEP_DUTY
#define SERVO_HBRIDGE_IO_TEST_STEP_DUTY 50U
#endif

#ifndef SERVO_HBRIDGE_IO_TEST_PULSE_MS
#define SERVO_HBRIDGE_IO_TEST_PULSE_MS 180U
#endif

#ifndef SERVO_HBRIDGE_IO_TEST_REST_MS
#define SERVO_HBRIDGE_IO_TEST_REST_MS 900U
#endif

#ifndef SERVO_HBRIDGE_IO_TEST_CYCLE_REST_MS
#define SERVO_HBRIDGE_IO_TEST_CYCLE_REST_MS 2000U
#endif

static void io_test_heartbeat(void)
{
  Board_StatusHeartbeat();
}

static void io_test_wait_ms(uint16_t ms)
{
  uint32_t start = HAL_GetTick();

  while ((uint32_t)(HAL_GetTick() - start) < ms)
  {
    io_test_heartbeat();
  }
}

static void io_test_set_duty(int8_t direction, uint16_t duty)
{
  int16_t signed_duty = 0;

  if (duty > HBRIDGE_DUTY_MAX)
  {
    duty = HBRIDGE_DUTY_MAX;
  }

  if (direction > 0)
  {
    signed_duty = (int16_t)duty;
  }
  else if (direction < 0)
  {
    signed_duty = -(int16_t)duty;
  }

  HBridge_SetSignedDuty(signed_duty);
}

static void io_test_safe_step_pulse(int8_t direction)
{
  uint16_t max_duty = SERVO_HBRIDGE_IO_TEST_MAX_DUTY;
  uint16_t step_duty = SERVO_HBRIDGE_IO_TEST_STEP_DUTY;

  if (max_duty > HBRIDGE_DUTY_MAX)
  {
    max_duty = HBRIDGE_DUTY_MAX;
  }
  if (step_duty == 0U)
  {
    step_duty = 1U;
  }

  for (uint16_t duty = step_duty; duty <= max_duty; duty = (uint16_t)(duty + step_duty))
  {
    io_test_set_duty(direction, duty);
    io_test_wait_ms(SERVO_HBRIDGE_IO_TEST_PULSE_MS);
    HBridge_Coast();
    io_test_wait_ms(SERVO_HBRIDGE_IO_TEST_REST_MS);
  }
}

static void io_test_frequency_cycle(uint16_t frequency_hz)
{
  HBridge_SetFrequency(frequency_hz);
  HBridge_Coast();

  io_test_wait_ms(SERVO_HBRIDGE_IO_TEST_CYCLE_REST_MS);
  io_test_safe_step_pulse(1);
  io_test_wait_ms(SERVO_HBRIDGE_IO_TEST_CYCLE_REST_MS);
  io_test_safe_step_pulse(-1);
  io_test_wait_ms(SERVO_HBRIDGE_IO_TEST_CYCLE_REST_MS);
}

#if SERVO_ENABLE_ADC_LED_TEST
#define ADC_LED_TEST_MIN_RAW      213U
#define ADC_LED_TEST_MAX_RAW      3900U
#define ADC_LED_TEST_CENTER_RAW   ((ADC_LED_TEST_MIN_RAW + ADC_LED_TEST_MAX_RAW) / 2U)
#define ADC_LED_TEST_OFF_BAND     12U

static volatile uint16_t s_adc_led_test_raw;
static volatile int16_t s_adc_led_test_duty;
static volatile uint16_t s_adc_led_test_min_raw = 0xFFFFU;
static volatile uint16_t s_adc_led_test_max_raw;
static volatile uint16_t s_adc_led_test_vdd_mv;
static volatile uint16_t s_adc_led_test_min_mv;
static volatile uint16_t s_adc_led_test_max_mv;

static int16_t io_test_adc_to_signed_duty(uint16_t adc_raw)
{
  uint16_t duty;

  if (adc_raw <= (ADC_LED_TEST_MIN_RAW + ADC_LED_TEST_OFF_BAND))
  {
    return 0;
  }

  if (adc_raw >= ADC_LED_TEST_MAX_RAW)
  {
    return HBRIDGE_DUTY_MAX;
  }

  if (adc_raw < ADC_LED_TEST_CENTER_RAW)
  {
    duty = (uint16_t)((((uint32_t)adc_raw - ADC_LED_TEST_MIN_RAW) * HBRIDGE_DUTY_MAX) /
                      (ADC_LED_TEST_CENTER_RAW - ADC_LED_TEST_MIN_RAW));
    return -(int16_t)duty;
  }

  duty = (uint16_t)((((uint32_t)adc_raw - ADC_LED_TEST_CENTER_RAW) * HBRIDGE_DUTY_MAX) /
                    (ADC_LED_TEST_MAX_RAW - ADC_LED_TEST_CENTER_RAW));
  return (int16_t)duty;
}

static void run_adc_led_test_loop(void)
{
  HBridge_SetFrequency(1000U);

  while (1)
  {
    uint16_t adc_raw = ADC_Feedback_UpdateFiltered();
    int16_t duty = io_test_adc_to_signed_duty(adc_raw);
    uint16_t vdd_mv = ADC_Feedback_GetVddMv();

    s_adc_led_test_raw = adc_raw;
    s_adc_led_test_duty = duty;
    s_adc_led_test_vdd_mv = vdd_mv;
    if (adc_raw < s_adc_led_test_min_raw)
    {
      s_adc_led_test_min_raw = adc_raw;
      s_adc_led_test_min_mv = (uint16_t)(((uint32_t)adc_raw * vdd_mv) / 4095U);
    }
    if (adc_raw > s_adc_led_test_max_raw)
    {
      s_adc_led_test_max_raw = adc_raw;
      s_adc_led_test_max_mv = (uint16_t)(((uint32_t)adc_raw * vdd_mv) / 4095U);
    }
		  HBridge_SetSignedDuty(duty);
    io_test_wait_ms(5U);
  }
}
#endif

static void run_hbridge_io_test(void)
{
  GPIO_InitTypeDef gpio = {0};

  Board_Init();

  __HAL_RCC_GPIOA_CLK_ENABLE();
  gpio.Pin = GPIO_PIN_5;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_PULLDOWN;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &gpio);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);

  Servo_Params_Init();
#if SERVO_ENABLE_ADC_LED_TEST
  ADC_Feedback_Init();
#endif
  HBridge_Init();
  HBridge_SetFrequency(1000U);
  Board_MotorTimerInit();

#if SERVO_ENABLE_ADC_LED_TEST
  run_adc_led_test_loop();
#endif

  while (1)
  {
    io_test_frequency_cycle(1000U);
  }
}
#endif

int entry(void)
{
  app_use_flash_vector_table();

#if SERVO_PA6_SINGLE_PULSE_TEST
  {
    GPIO_InitTypeDef gpio = {0};
    volatile uint32_t delay_loops;
    (void)g_servo_firmware_version[0];
    HAL_Init();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    gpio.Pin = GPIO_PIN_6;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_PULLDOWN;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &gpio);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
    HAL_Delay(500U);
    for (;;)
    {
      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_SET);
      delay_loops = (SystemCoreClock * SERVO_PA6_SINGLE_PULSE_WIDTH_US) / 3000000U;
      while (delay_loops-- > 0U) { __NOP(); }
      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_6, GPIO_PIN_RESET);
      delay_loops = (SystemCoreClock * (10000U - SERVO_PA6_SINGLE_PULSE_WIDTH_US)) / 3000000U;
      while (delay_loops-- > 0U) { __NOP(); }
    }
  }
#endif

#if SERVO_ENABLE_PA7_SQUARE_TEST
  run_pa7_square_test();
#endif

#if SERVO_ENABLE_PA7_TJC_TEST
  run_pa7_tjc_test();
#endif

#if SERVO_ENABLE_LCDM_RUNTIME_UI_TEST
  run_lcdm_runtime_ui_test();
#endif

#if SERVO_ENABLE_HBRIDGE_IO_TEST
  run_hbridge_io_test();
#endif

  /* 主程序入口：先让所有输出进入安全状态，再启动输入/反馈/控制闭环。 */
  Board_Init();
  HBridge_Init();
  Servo_Params_Init();
  app_model_store_init_context();
  Servo_Adaptive_Init();
  g_servo_model_record_valid = Servo_ModelStore_IsValid() ? 1U : 0U;
  ADC_Feedback_Init();
#if !SERVO_ENABLE_INTERNAL_STEP_TEST || SERVO_R01_EXTERNAL_INPUT_TEST
  PWM_Input_Init();
#endif
  Servo_Control_Init();
  TJC_LCDM_Init();
  Board_MotorTimerInit();

  uint32_t last_control_ms = HAL_GetTick();
#if SERVO_R01_CENTER_RETURN_TEST
  uint32_t last_center_adc_ms = 0U;
#endif

  while (1)
  {
    uint32_t now_ms = HAL_GetTick();
#if SERVO_R01_PRODUCTION_LOOP_TEST
    uint16_t test_pulse_us = 1500U;
#if SERVO_R01_EXTERNAL_INPUT_TEST
    {
      PWM_InputSample input = PWM_Input_GetSample();
      test_pulse_us = PWM_Input_GetCommandUs();
      g_r01_production_test_pulse_us = test_pulse_us;
      if ((g_r01_production_test_active == 0U) &&
          (g_r01_active_test_arm_request == 0x52303141UL))
      {
        uint16_t raw = ADC_Feedback_ReadRaw();
        int32_t anchor_error = (int32_t)ADC_Feedback_GetFiltered() -
                               SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC;
        if (anchor_error < 0) anchor_error = -anchor_error;
        if (!input.valid || !PWM_Input_IsFresh() ||
            ((int32_t)input.pulse_us - SERVO_R01_TEST_ANCHOR_PULSE_US < -2) ||
            ((int32_t)input.pulse_us - SERVO_R01_TEST_ANCHOR_PULSE_US > 2) ||
            anchor_error > 4 || raw <= 2U || raw >= 4093U)
        {
          g_r01_active_test_arm_request = 3U;
          g_r01_production_test_active = 0U;
          g_r01_test_sweep_result = 9U;
          HBridge_Coast();
        }
        else
        {
          HBridge_Coast();
          Servo_Control_Init();
          g_r01_test_sweep_result = 1U;
          g_r01_test_sweep_stage = 0U;
          g_r01_active_test_arm_request = 1U;
          g_r01_production_test_active = 1U;
          s_r01_production_test_start_ms = now_ms;
          HBridge_SetHardCoastDeadline(now_ms + SERVO_R01_TEST_TIMEOUT_MS);
        }
      }
      if (g_r01_production_test_active != 0U)
      {
        if (!input.valid || !PWM_Input_IsFresh() ||
            g_r01_prod_motion_locked != 0U ||
            (uint32_t)(now_ms - s_r01_production_test_start_ms) >=
                SERVO_R01_TEST_TIMEOUT_MS)
        {
          g_r01_production_test_active = 0U;
          g_r01_active_test_arm_request = 2U;
          HBridge_Coast();
        }
      }
      else
      {
        HBridge_Coast();
      }
    }
#else
#if SERVO_R01_LCD_ONLY_TEST
    test_pulse_us = (((now_ms / 1000U) & 1U) != 0U) ? 1550U : 1500U;
    g_r01_production_test_pulse_us = test_pulse_us;
    PWM_Input_SetTestPulse(test_pulse_us, now_ms);
    HBridge_Coast();
#else
#if SERVO_R01_TOUCH_JOG_TEST
    {
      TJC_LCDMTouchEvent touch;
      while (TJC_LCDM_ReadTouchEvent(&touch))
      {
        if (touch.event == 1U)
        {
          if ((g_r01_production_test_active != 0U) ||
              (s_r01_touch_jog_trace_active != 0U))
          {
            continue;
          }
          if ((touch.x >= 342U) && (touch.x <= 470U) &&
              (touch.y >= 58U) && (touch.y <= 104U))
            s_r01_touch_jog_direction = 1;
          else if ((touch.x >= 342U) && (touch.x <= 470U) &&
                   (touch.y >= 112U) && (touch.y <= 158U))
            s_r01_touch_jog_direction = -1;
          else
            continue;
          s_r01_touch_jog_anchor_adc = ADC_Feedback_ReadRaw();
          s_r01_touch_jog_live_adc = s_r01_touch_jog_anchor_adc;
          g_r01_touch_jog_feedback_adc = s_r01_touch_jog_anchor_adc;
          s_r01_touch_jog_start_ms = now_ms;
          s_r01_touch_jog_update_ms = now_ms - 1U;
          if (LcdmR01Jog_Begin(&s_r01_touch_jog_control,
                               s_r01_touch_jog_anchor_adc,
                               s_r01_touch_jog_direction, now_ms,
                               &s_r01_touch_jog_config))
          {
            r01_touch_jog_trace_begin(now_ms);
            g_r01_touch_jog_target_adc = s_r01_touch_jog_control.target_adc;
            HBridge_SetHardCoastDeadline(now_ms + SERVO_R01_TOUCH_JOG_MAX_MS);
            g_r01_production_test_active = 1U;
            g_r01_active_test_arm_request = 1U;
          }
          else
          {
            s_r01_touch_jog_direction = 0;
            g_r01_production_test_active = 0U;
            g_r01_active_test_arm_request = 2U;
            HBridge_Coast();
          }
        }
        else
        {
          if (g_r01_production_test_active == 0U)
          {
            continue;
          }
          s_r01_touch_jog_direction = 0;
          LcdmR01Jog_Abort(&s_r01_touch_jog_control);
          g_r01_production_test_active = 0U;
          g_r01_active_test_arm_request = 2U;
          HBridge_Coast();
        }
      }

      if (g_r01_production_test_active != 0U)
      {
        if (now_ms != s_r01_touch_jog_update_ms)
        {
          LcdmR01JogOutput jog_output;
          s_r01_touch_jog_live_adc = ADC_Feedback_ReadRaw();
          jog_output = LcdmR01Jog_Update(&s_r01_touch_jog_control,
                                         s_r01_touch_jog_live_adc, now_ms,
                                         &s_r01_touch_jog_config);
          g_r01_touch_jog_feedback_adc = s_r01_touch_jog_control.previous_adc;
          s_r01_touch_jog_update_ms = now_ms;
          if (jog_output.active == 0U)
          {
            s_r01_touch_jog_direction = 0;
            g_r01_production_test_active = 0U;
            g_r01_active_test_arm_request = 2U;
            HBridge_Coast();
          }
          else
          {
            HBridge_SetSignedDuty(jog_output.duty_permille);
          }
        }
      }
      else
      {
        HBridge_Coast();
      }
      test_pulse_us = (s_r01_touch_jog_direction > 0) ? 1550U :
                      ((s_r01_touch_jog_direction < 0) ? 1450U : 1500U);
      g_r01_production_test_pulse_us = test_pulse_us;
      PWM_Input_SetTestPulse(test_pulse_us, now_ms);
      r01_touch_jog_trace_sample(now_ms);
    }
#else
#if SERVO_R01_CENTER_RETURN_TEST
    if ((uint32_t)(now_ms - last_center_adc_ms) >= 20U)
    {
      last_center_adc_ms = now_ms;
      g_r01_center_live_adc = ADC_Feedback_ReadRaw();
      g_r01_center_target_adc = Servo_Control_MapPulseToAdc(1500U);
    }
#endif
    if ((g_r01_production_test_active == 0U) &&
        (g_r01_active_test_arm_request == 0x52303141UL))
    {
#if SERVO_R01_EXPLICIT_ARM && SERVO_R01_PRODUCTION_LOOP_TEST && \
    !SERVO_R01_CENTER_RETURN_TEST && !SERVO_R01_TOUCH_JOG_TEST && \
    !SERVO_R01_LCD_ONLY_TEST
      /* Reject a fresh arm on a rail-saturated feedback input. This is a
       * diagnostic-only interlock: an open PA4 lead previously produced
       * raw=4095 and must never be treated as a valid motion anchor. */
      {
        uint16_t arm_raw_adc = ADC_Feedback_ReadRaw();
        if ((arm_raw_adc <= 2U) || (arm_raw_adc >= 4093U))
        {
          g_r01_active_test_arm_request = 3U;
          g_r01_production_test_active = 0U;
          g_r01_test_sweep_result = 9U; /* feedback at ADC rail; arm refused */
          HBridge_Coast();
          continue;
        }
      }
#endif
#if SERVO_R01_CENTER_RETURN_TEST
      if ((g_r01_center_live_adc < 200U) || (g_r01_center_live_adc > 900U))
      {
        g_r01_active_test_arm_request = 3U;
        g_r01_center_result = 6U;
      }
      else
      {
        g_r01_center_start_adc = g_r01_center_live_adc;
        g_r01_center_result = 1U;
#endif
#if !SERVO_R01_TEST_STAIRCASE && !SERVO_R01_CENTER_RETURN_TEST && !SERVO_R01_TOUCH_JOG_TEST && !SERVO_R01_LCD_ONLY_TEST
      int16_t step = g_r01_prod_requested_step_us;
      g_r01_prod_requested_step_us = 0;
      s_r01_production_ramp = g_r01_prod_requested_ramp == 1U;
      g_r01_prod_requested_ramp = 0U;
#if !SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && !SERVO_R01_TEST_STAIRCASE
      g_r01_prod_ramp_seen = 0U;
#else
      s_r01_production_ramp = false;
#endif
      g_r01_prod_micro_trace_count = 0U;
      s_r01_prod_micro_trace_last_ms = now_ms;
      if (s_r01_production_ramp && step != 3 && step != -3)
      {
        g_r01_active_test_arm_request = 3U;
        HBridge_Coast();
        continue;
      }
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
      /* The direct-micro CLI step is signed. A zero SWD override means use
       * this build-time value; never infer its sign from the anchor side. */
      s_r01_production_step_us = (step == 0) ?
          (int16_t)SERVO_R01_TEST_STEP_US : step;
#else
      if (step == 0)
      {
        /* No SWD override means use the signed build-time direct step. */
        s_r01_production_step_us = (int16_t)SERVO_R01_TEST_STEP_US;
      }
      else if (step >= -200 && step <= 200)
      {
        s_r01_production_step_us = step;
      }
      else
      {
        s_r01_production_step_us = (SERVO_R01_TEST_ANCHOR_PULSE_US > 1500U) ?
            -(int16_t)SERVO_R01_TEST_STEP_US : (int16_t)SERVO_R01_TEST_STEP_US;
      }
#endif
      Servo_Control_Init();
#endif
#if SERVO_R01_EXPLICIT_ARM && SERVO_R01_PRODUCTION_LOOP_TEST && \
    SERVO_R01_TEST_STAIRCASE && !SERVO_R01_CENTER_RETURN_TEST
      /* A staircase may be armed again after its previous one-shot has
       * coasted. Re-seed controller state/position anchors from the live
       * feedback each time; otherwise the second run compares against a
       * stale first-run anchor and can spuriously trip its travel guard. */
      HBridge_Coast();
      Servo_Control_Init();
#endif
#if SERVO_R01_TEST_STOP_BRAKE_MS > 0U
      s_r01_stop_brake_active = 0U;
      s_r01_stop_brake_update_ms = now_ms - 1U;
#endif
      g_r01_active_test_arm_request = 1U;
      g_r01_production_test_active = 1U;
      s_r01_production_test_start_ms = now_ms;
#if SERVO_R01_PRODUCTION_LOOP_TEST && !SERVO_R01_TOUCH_JOG_TEST && !SERVO_R01_LCD_ONLY_TEST
      g_r01_prod_micro_trace_count = 0U;
      s_r01_prod_micro_trace_last_ms = now_ms;
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC && SERVO_R01_ADC_CAPTURE_ON_OUTPUT
      g_adc_diag_snapshot_request = 0U;
      g_adc_diag_snapshot_ack = 0U;
#endif
#endif
#if SERVO_R01_TEST_STAIRCASE
      HBridge_SetHardCoastDeadline(now_ms + SERVO_R01_TEST_TIMEOUT_MS);
#endif
      g_r01_test_sweep_stage = 0U;
      g_r01_test_sweep_result = 1U;
#if SERVO_R01_TEST_STAIRCASE
      g_r01_test_sweep_baseline_adc = ADC_Feedback_ReadRaw();
      s_r01_test_sweep_filtered_baseline_adc = ADC_Feedback_GetFiltered();
#if SERVO_R01_TEST_STOP_BRAKE_MS > 0U
      r01_stop_velocity_seed(s_r01_test_sweep_filtered_baseline_adc,
                             ADC_Feedback_GetRawSampleMs());
#endif
      g_r01_test_sweep_delta_adc = 0U;
      g_r01_test_sweep_filtered_delta_adc = 0;
      g_r01_test_sweep_peak_delta_adc = 0U;
      g_r01_test_sweep_confirm_count = 0U;
      g_r01_test_sweep_limit_trip_filtered_delta_adc = 0;
      g_r01_test_sweep_limit_trip_raw_delta_adc = 0;
      g_r01_test_sweep_limit_trip_sample_ms = 0U;
      g_r01_test_sweep_limit_trip_valid = 0U;
      s_r01_test_sweep_return_confirm = 0U;
      s_r01_test_sweep_limit_confirm = 0U;
      s_r01_test_sweep_motion_last_sample_ms = ADC_Feedback_GetRawSampleMs();
      s_r01_test_sweep_limit_last_sample_ms = ADC_Feedback_GetRawSampleMs();
      s_r01_test_sweep_last_feedback_ms = ADC_Feedback_GetRawSampleMs();
      s_r01_test_sweep_drive_seen = 0U;
#endif
#if SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U
      /* Preload travel only qualifies the mechanical direction. The measured
       * baseline is sampled when preload begins, after the anchor approach. */
      g_r01_test_sweep_confirm_count = 0U;
      s_r01_test_sweep_last_feedback_ms = ADC_Feedback_GetRawSampleMs();
      s_r01_test_preload_complete = 0U;
      g_r01_test_preload_motion_confirmed = 0U;
      g_r01_test_preload_micro_ready = 0U;
      s_r01_test_preload_motion_confirm_ms = 0U;
#endif
#if SERVO_R01_CENTER_RETURN_TEST
      }
#endif
    }
    if (g_r01_production_test_active != 0U)
    {
      uint32_t elapsed_ms = (uint32_t)(now_ms - s_r01_production_test_start_ms);
#if SERVO_R01_CENTER_RETURN_TEST
      if (elapsed_ms >= 9000U)
      {
        g_r01_center_result = 5U;
        g_r01_production_test_active = 0U;
        g_r01_active_test_arm_request = 2U;
        HBridge_Coast();
      }
#else
#if SERVO_R01_TEST_STAIRCASE
      {
        uint32_t preload_end_ms = SERVO_R01_TEST_STAIRCASE_PREHOLD_MS +
                                  SERVO_R01_TEST_PRELOAD_HOLD_MS;
        uint32_t staircase_elapsed_ms = (elapsed_ms > preload_end_ms) ?
            (elapsed_ms - preload_end_ms) : 0U;
        uint32_t stage = staircase_elapsed_ms / SERVO_R01_TEST_DWELL_MS;
        uint32_t max_stage = SERVO_R01_TEST_STAIRCASE_RANGE_US /
                             SERVO_R01_TEST_STEP_US;
        uint32_t ramp_ms = preload_end_ms +
                           (max_stage + 1U) * SERVO_R01_TEST_DWELL_MS;
        int32_t direction = (SERVO_R01_TEST_STAIRCASE_DIRECTION != 0) ?
            SERVO_R01_TEST_STAIRCASE_DIRECTION :
            ((SERVO_R01_TEST_ANCHOR_PULSE_US > 1500U) ? -1 : 1);
        if (elapsed_ms < SERVO_R01_TEST_STAIRCASE_PREHOLD_MS)
        {
          test_pulse_us = SERVO_R01_TEST_ANCHOR_PULSE_US;
        }
        else if ((SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U) &&
                 (elapsed_ms < preload_end_ms))
        {
          test_pulse_us = (uint16_t)((int32_t)SERVO_R01_TEST_ANCHOR_PULSE_US +
                                     SERVO_R01_TEST_PRELOAD_STEP_US);
          if (s_r01_test_preload_complete == 0U)
          {
            g_r01_test_sweep_baseline_adc = ADC_Feedback_GetFiltered();
            g_r01_test_sweep_confirm_count = 0U;
            s_r01_test_sweep_last_feedback_ms = ADC_Feedback_GetRawSampleMs();
            s_r01_test_preload_complete = 1U;
          }
          uint32_t sample_ms = ADC_Feedback_GetRawSampleMs();
          if (sample_ms != s_r01_test_sweep_last_feedback_ms)
          {
            s_r01_test_sweep_last_feedback_ms = sample_ms;
            int32_t travel = (int32_t)ADC_Feedback_GetFiltered() -
                             g_r01_test_sweep_baseline_adc;
            if (SERVO_R01_TEST_PRELOAD_STEP_US < 0) travel = -travel;
            if (travel >= 3)
            {
              if (g_r01_test_sweep_confirm_count < 3U)
                g_r01_test_sweep_confirm_count++;
            }
            else g_r01_test_sweep_confirm_count = 0U;
          }
        }
        else
        {
          if ((SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U) &&
              (s_r01_test_preload_complete != 2U))
          {
            if ((s_r01_test_preload_complete != 1U) ||
                (g_r01_test_sweep_confirm_count < 3U))
            {
              g_r01_test_sweep_result = 11U;
              g_r01_production_test_active = 0U;
              g_r01_active_test_arm_request = 2U;
              HBridge_Coast();
              continue;
            }
            g_r01_test_sweep_baseline_adc = ADC_Feedback_ReadRaw();
            s_r01_test_sweep_filtered_baseline_adc = ADC_Feedback_GetFiltered();
            g_r01_test_sweep_confirm_count = 0U;
            s_r01_test_sweep_motion_last_sample_ms = ADC_Feedback_GetRawSampleMs();
            s_r01_test_preload_complete = 2U;
          }
          if (stage > max_stage) stage = max_stage;
          g_r01_test_sweep_stage = (uint8_t)stage;
          if (g_r01_test_sweep_result == 2U)
          {
            test_pulse_us = 1500U;
          }
          else if (stage == 0U)
          {
            test_pulse_us = (uint16_t)((int32_t)SERVO_R01_TEST_ANCHOR_PULSE_US +
                SERVO_R01_TEST_PRELOAD_STEP_US);
          }
          else
          {
            int32_t pulse = (int32_t)SERVO_R01_TEST_ANCHOR_PULSE_US +
                SERVO_R01_TEST_PRELOAD_STEP_US +
                (direction * (int32_t)stage * SERVO_R01_TEST_STEP_US);
            test_pulse_us = (uint16_t)pulse;
          }
          if ((g_r01_test_sweep_result == 1U) &&
              (elapsed_ms >= ramp_ms) &&
              (elapsed_ms < ramp_ms + SERVO_R01_TEST_STAIRCASE_HOLD_MS))
          {
            int32_t endpoint = (int32_t)SERVO_R01_TEST_ANCHOR_PULSE_US +
                SERVO_R01_TEST_PRELOAD_STEP_US +
                (direction * (int32_t)SERVO_R01_TEST_STAIRCASE_RANGE_US);
            test_pulse_us = (uint16_t)endpoint;
          }
          else if ((g_r01_test_sweep_result == 1U) &&
                   (elapsed_ms >= ramp_ms + SERVO_R01_TEST_STAIRCASE_HOLD_MS))
          {
            if (g_r01_test_sweep_confirm_count >= 3U)
            {
#if SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT
              /* Endpoint-comparison run: stop at +range and coast. Do not
               * return to center before measuring cumulative displacement. */
              g_r01_test_sweep_result = 6U;
              g_r01_production_test_active = 0U;
              g_r01_active_test_arm_request = 2U;
              HBridge_Coast();
              test_pulse_us = (uint16_t)((int32_t)SERVO_R01_TEST_ANCHOR_PULSE_US +
                  SERVO_R01_TEST_PRELOAD_STEP_US +
                  (direction * (int32_t)SERVO_R01_TEST_STAIRCASE_RANGE_US));
#else
              g_r01_test_sweep_result = 2U;
              test_pulse_us = 1500U;
#endif
            }
            else
            {
              g_r01_test_sweep_result = 7U;
              g_r01_production_test_active = 0U;
              g_r01_active_test_arm_request = 2U;
              HBridge_Coast();
              test_pulse_us = 1500U;
            }
          }
          else if (elapsed_ms >= 15000U)
          {
            g_r01_test_sweep_result = 5U;
            g_r01_production_test_active = 0U;
            g_r01_active_test_arm_request = 2U;
            HBridge_Coast();
            test_pulse_us = 1500U;
          }
        }
      }
#else
      /* One controlled step only: settle/coast at the selected anchor, then
       * hold the opposite command until the ADC guard or global timeout. */
      if (elapsed_ms < SERVO_R01_TEST_DIRECT_PREHOLD_MS)
      {
        test_pulse_us = SERVO_R01_TEST_ANCHOR_PULSE_US;
      }
      else if (SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U &&
               ((g_r01_test_preload_motion_confirmed == 0U &&
                 elapsed_ms < SERVO_R01_TEST_DIRECT_PREHOLD_MS +
                              SERVO_R01_TEST_PRELOAD_HOLD_MS) ||
                (g_r01_test_preload_motion_confirmed != 0U &&
                 (uint32_t)(now_ms - s_r01_test_preload_motion_confirm_ms) < 50U)))
      {
        test_pulse_us = (uint16_t)((int32_t)SERVO_R01_TEST_ANCHOR_PULSE_US +
                                   SERVO_R01_TEST_PRELOAD_STEP_US);
#if SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U && !SERVO_R01_TEST_STAIRCASE
        if ((s_r01_test_preload_complete == 0U) &&
            (g_r01_test_preload_motion_confirmed == 0U))
        {
          g_r01_test_sweep_baseline_adc = ADC_Feedback_GetFiltered();
          g_r01_test_sweep_confirm_count = 0U;
          s_r01_test_sweep_last_feedback_ms = ADC_Feedback_GetRawSampleMs();
          s_r01_test_preload_complete = 1U;
        }
        uint32_t sample_ms = ADC_Feedback_GetRawSampleMs();
        if ((g_r01_test_preload_motion_confirmed == 0U) &&
            (sample_ms != s_r01_test_sweep_last_feedback_ms))
        {
          s_r01_test_sweep_last_feedback_ms = sample_ms;
          int32_t travel = (int32_t)ADC_Feedback_GetFiltered() -
                           g_r01_test_sweep_baseline_adc;
          if (SERVO_R01_TEST_PRELOAD_STEP_US < 0) travel = -travel;
          if (travel >= 3)
          {
            if (g_r01_test_sweep_confirm_count < 3U)
              g_r01_test_sweep_confirm_count++;
            if (g_r01_test_sweep_confirm_count >= 3U)
            {
              s_r01_test_preload_complete = 3U;
              g_r01_test_preload_motion_confirmed = 1U;
              s_r01_test_preload_motion_confirm_ms = now_ms;
            }
          }
          else g_r01_test_sweep_confirm_count = 0U;
        }
#endif
      }
      else
      {
        int16_t step = s_r01_production_step_us;
#if SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U && !SERVO_R01_TEST_STAIRCASE
        if (g_r01_test_sweep_stage == 0U)
        {
          if ((s_r01_test_preload_complete != 1U &&
               s_r01_test_preload_complete != 3U) ||
              g_r01_test_sweep_confirm_count < 3U ||
              (int32_t)step * SERVO_R01_TEST_PRELOAD_STEP_US <= 0)
          {
            /* No confirmed same-direction take-up: do not issue a microstep
             * or report a sensitivity failure. Keep the hard stop intact. */
            g_r01_test_sweep_result = 11U;
            g_r01_production_test_active = 0U;
            g_r01_active_test_arm_request = 2U;
            HBridge_Coast();
            continue;
          }
          g_r01_test_sweep_baseline_adc = ADC_Feedback_GetFiltered();
          s_r01_test_preload_complete = 2U;
          g_r01_test_preload_micro_ready = 1U;
          g_r01_test_sweep_stage = 1U;
        }
#endif
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U
        uint32_t micro_elapsed_ms =
            (uint32_t)(now_ms - s_r01_test_preload_motion_confirm_ms);
        unsigned micro_index = (micro_elapsed_ms > 50U) ?
            ((micro_elapsed_ms - 50U) / 20U + 1U) : 1U;
        unsigned magnitude = step < 0 ? (unsigned)-step : (unsigned)step;
        if (micro_index > magnitude) micro_index = magnitude;
        step = step < 0 ? -(int16_t)micro_index : (int16_t)micro_index;
        g_r01_test_sweep_stage = (uint8_t)micro_index;
#endif
#if !SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && !SERVO_R01_TEST_STAIRCASE
        if (s_r01_production_ramp)
        {
          unsigned index = (elapsed_ms - SERVO_R01_TEST_DIRECT_PREHOLD_MS) / 20U + 1U;
          if (index > 3U) index = 3U;
          step = (step < 0) ? -(int16_t)index : (int16_t)index;
        }
#endif
        test_pulse_us = (uint16_t)((int32_t)SERVO_R01_TEST_ANCHOR_PULSE_US +
                                   SERVO_R01_TEST_PRELOAD_STEP_US + step);
      }
#if !SERVO_R01_TEST_STAIRCASE
      if (elapsed_ms >= SERVO_R01_TEST_DIRECT_PREHOLD_MS &&
          elapsed_ms < SERVO_R01_TEST_DIRECT_PREHOLD_MS +
                       SERVO_R01_TEST_PRELOAD_HOLD_MS +
                       SERVO_R01_TEST_DIRECT_HOLD_MS &&
          g_r01_prod_motion_locked == 0U)
      {
        HBridge_SetHardCoastDeadline(s_r01_production_test_start_ms +
                                     SERVO_R01_TEST_DIRECT_PREHOLD_MS +
                                     SERVO_R01_TEST_PRELOAD_HOLD_MS +
                                     SERVO_R01_TEST_DIRECT_HOLD_MS);
      }
#endif
      if ((g_r01_prod_motion_locked != 0U) ||
#if SERVO_R01_TEST_STAIRCASE
          (elapsed_ms >= SERVO_R01_TEST_TIMEOUT_MS))
#else
          (elapsed_ms >= SERVO_R01_TEST_DIRECT_PREHOLD_MS +
                         SERVO_R01_TEST_PRELOAD_HOLD_MS +
                         SERVO_R01_TEST_DIRECT_HOLD_MS))
#endif
      {
        g_r01_production_test_active = 0U;
        g_r01_active_test_arm_request = 2U;
        test_pulse_us = 1500U;
        HBridge_Coast();
      }
#endif
    }
    g_r01_production_test_pulse_us = test_pulse_us;
    PWM_Input_SetTestPulse(test_pulse_us, now_ms);
#endif /* SERVO_R01_TOUCH_JOG_TEST */
#endif /* SERVO_R01_LCD_ONLY_TEST */
#endif /* SERVO_R01_EXTERNAL_INPUT_TEST */
#endif
#endif /* SERVO_R01_PRODUCTION_LOOP_TEST */
    /* 控制循环固定 1ms 调用一次，避免主循环快慢影响舵机响应。 */
    if ((uint32_t)(now_ms - last_control_ms) >= SERVO_CONTROL_PERIOD_MS)
    {
      last_control_ms = now_ms;
#if SERVO_R01_PRODUCTION_LOOP_TEST
#if SERVO_R01_LCD_ONLY_TEST
      HBridge_Coast();
#else
#if SERVO_R01_TOUCH_JOG_TEST
      /* Touch-jog controller updates signed duty on each distinct ms tick. */
#else
      if (g_r01_production_test_active != 0U)
      {
        Servo_Control_Update1ms();
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC && SERVO_R01_ADC_CAPTURE_ON_OUTPUT
        /* Capture one coherent PA4 x4 / VREFINT batch after the diagnostic
         * actually applies bridge duty, rather than a coasted pre-arm batch. */
        if ((HBridge_GetDuty() != 0) && (g_adc_diag_snapshot_ack == 0U))
        {
          g_adc_diag_snapshot_request = 1U;
        }
#endif
#if !SERVO_R01_TEST_STAIRCASE && !SERVO_R01_CENTER_RETURN_TEST
        ServoStatus micro_status = Servo_Control_GetStatus();
#if !SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
        if (s_r01_production_ramp)
        {
          int16_t index = (int16_t)((int32_t)micro_status.input_us - SERVO_R01_TEST_ANCHOR_PULSE_US);
          if (index < 0) index = (int16_t)-index;
          if (micro_status.input_valid && index >= 1 && index <= 3)
          {
            g_r01_prod_ramp_target_adc[index - 1] = micro_status.target_adc;
            g_r01_prod_ramp_seen |= (uint8_t)(1U << (index - 1));
          }
        }
#endif
        uint32_t elapsed_ms = now_ms - s_r01_production_test_start_ms;
        uint32_t trace_start_ms = SERVO_R01_TEST_DIRECT_PREHOLD_MS +
                                  R01_PROD_MICRO_TRACE_START_OFFSET_MS +
                                  (s_r01_production_ramp ? 40U : 0U);
        if (elapsed_ms >= trace_start_ms &&
            now_ms - s_r01_prod_micro_trace_last_ms >= R01_PROD_MICRO_TRACE_INTERVAL_MS &&
            g_r01_prod_micro_trace_count < R01_PROD_MICRO_TRACE_SAMPLES)
        {
          uint8_t row = g_r01_prod_micro_trace_count;
          /* Pack low bytes of the fresh-raw tick and test elapsed time into
           * the first word. Direct microstep diagnostics use a 1-ms cadence
           * so short drive/brake phases remain visible without extra RAM. */
          g_r01_prod_micro_trace[row][0] =
              (uint16_t)(((ADC_Feedback_GetRawSampleMs() & 0xFFU) << 8U) |
                         ((elapsed_ms - trace_start_ms) & 0xFFU));
          g_r01_prod_micro_trace[row][1] = ADC_Feedback_GetRaw();
          g_r01_prod_micro_trace[row][2] = micro_status.feedback_adc;
          g_r01_prod_micro_trace[row][3] = (uint16_t)HBridge_GetDuty();
          g_r01_prod_micro_trace[row][4] = ADC_Feedback_GetVddMv();
          s_r01_prod_micro_trace_last_ms = now_ms;
          g_r01_prod_micro_trace_count = row + 1U;
        }
#endif
#if SERVO_R01_TEST_STAIRCASE && !SERVO_R01_CENTER_RETURN_TEST
#if !(SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS > 0U && \
      SERVO_R01_TEST_STAIRCASE_RANGE_US <= 3U)
        if ((uint32_t)(now_ms - s_r01_production_test_start_ms) >=
                R01_PROD_MICRO_TRACE_START_OFFSET_MS &&
            (uint32_t)(now_ms - s_r01_prod_micro_trace_last_ms) >=
                R01_PROD_MICRO_TRACE_INTERVAL_MS &&
            g_r01_prod_micro_trace_count < R01_PROD_MICRO_TRACE_SAMPLES)
        {
          uint8_t row = g_r01_prod_micro_trace_count;
          uint32_t elapsed_ms = now_ms - s_r01_production_test_start_ms;
          ServoStatus trace_status = Servo_Control_GetStatus();
          /* Reuse the existing trace buffer. Pack sample tick and elapsed time
           * into word 0; align raw/filter ADC, signed duty, and VDD thereafter. */
          g_r01_prod_micro_trace[row][0] =
              (uint16_t)(((ADC_Feedback_GetRawSampleMs() & 0xFFU) << 8U) |
                         (elapsed_ms & 0xFFU));
          g_r01_prod_micro_trace[row][1] = ADC_Feedback_GetRaw();
          g_r01_prod_micro_trace[row][2] = trace_status.feedback_adc;
          g_r01_prod_micro_trace[row][3] = (uint16_t)HBridge_GetDuty();
          g_r01_prod_micro_trace[row][4] = ADC_Feedback_GetVddMv();
          s_r01_prod_micro_trace_last_ms = now_ms;
          g_r01_prod_micro_trace_count = row + 1U;
        }
#endif
#endif
#if SERVO_R01_TEST_STAIRCASE && !SERVO_R01_CENTER_RETURN_TEST
        {
          int32_t signed_displacement = (int32_t)ADC_Feedback_GetRaw() -
                                        (int32_t)g_r01_test_sweep_baseline_adc;
          int32_t displacement = signed_displacement;
          ServoStatus sweep_status = Servo_Control_GetStatus();
          int32_t filtered_displacement = (int32_t)sweep_status.feedback_adc -
                                          (int32_t)s_r01_test_sweep_filtered_baseline_adc;
          int32_t abs_filtered_displacement = filtered_displacement;
          int32_t endpoint_error_adc = sweep_status.error_adc;
          if (endpoint_error_adc < 0) endpoint_error_adc = -endpoint_error_adc;
          if (displacement < 0) displacement = -displacement;
          if (abs_filtered_displacement < 0) abs_filtered_displacement = -abs_filtered_displacement;
          g_r01_test_sweep_delta_adc = (int16_t)signed_displacement;
          g_r01_test_sweep_filtered_delta_adc = (int16_t)filtered_displacement;
#if !(SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS > 0U && \
      SERVO_R01_TEST_STAIRCASE_RANGE_US <= 3U)
          if (displacement > g_r01_test_sweep_peak_delta_adc)
            g_r01_test_sweep_peak_delta_adc = (uint16_t)displacement;
#endif
#if SERVO_R01_TEST_STOP_BRAKE_MS > 0U
          r01_stop_velocity_sample();
#endif
          if ((g_r01_test_sweep_result == 1U) &&
              (g_r01_test_sweep_stage >= 1U) &&
              (SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION != 0U))
          {
            uint32_t raw_sample_ms = ADC_Feedback_GetRawSampleMs();
            int32_t endpoint_direction = (SERVO_R01_TEST_STAIRCASE_DIRECTION != 0) ?
                SERVO_R01_TEST_STAIRCASE_DIRECTION :
                ((SERVO_R01_TEST_ANCHOR_PULSE_US > 1500U) ? -1 : 1);
            int32_t endpoint_pulse = (int32_t)SERVO_R01_TEST_ANCHOR_PULSE_US +
                endpoint_direction * (int32_t)SERVO_R01_TEST_STAIRCASE_RANGE_US;
            int32_t expected_direction =
                (Servo_Control_MapPulseToAdc((uint16_t)endpoint_pulse) >
                 Servo_Control_MapPulseToAdc(SERVO_R01_TEST_ANCHOR_PULSE_US)) ? 1 : -1;
            if (HBridge_GetDuty() != 0)
              s_r01_test_sweep_drive_seen = 1U;
            if (raw_sample_ms != s_r01_test_sweep_motion_last_sample_ms)
            {
              s_r01_test_sweep_motion_last_sample_ms = raw_sample_ms;
              if ((s_r01_test_sweep_drive_seen != 0U) &&
                  ((filtered_displacement * expected_direction) >=
                   (int32_t)SERVO_R01_TEST_MOTION_CONFIRM_ADC) &&
                  ((signed_displacement * expected_direction) >= 0))
              {
                if (g_r01_test_sweep_confirm_count <
                    SERVO_R01_TEST_MOTION_CONFIRM_SAMPLES)
                  g_r01_test_sweep_confirm_count++;
              }
              else
              {
                g_r01_test_sweep_confirm_count = 0U;
              }
            }
            if (g_r01_test_sweep_confirm_count >=
                SERVO_R01_TEST_MOTION_CONFIRM_SAMPLES)
            {
              g_r01_test_sweep_result = 8U;
              g_r01_production_test_active = 0U;
              g_r01_active_test_arm_request = 2U;
#if SERVO_R01_TEST_STOP_BRAKE_MS > 0U
              uint32_t brake_start_ms = HAL_GetTick();
              uint16_t brake_feedback = sweep_status.feedback_adc;
              g_r01_prod_micro_trace_count = 0U;
              s_r01_prod_micro_trace_last_ms = brake_start_ms - 1U;
              s_r01_stop_brake_start_ms = brake_start_ms;
              s_r01_stop_brake_direction = (int8_t)expected_direction;
              HBridge_SetHardCoastDeadline(brake_start_ms +
                                           SERVO_R01_TEST_STOP_BRAKE_MS);
              s_r01_stop_brake_active = 1U;
              s_r01_stop_velocity_previous_adc = brake_feedback;
              s_r01_stop_velocity_last_sample_ms =
                  ADC_Feedback_GetRawSampleMs();
              r01_stop_brake_apply();
#else
              HBridge_Coast();
#endif
            }
          }
          else if ((g_r01_test_sweep_result == 1U) &&
#if SERVO_R01_TEST_PRELOAD_HOLD_MS == 0U
              (g_r01_test_sweep_stage >=
#else
              (s_r01_test_preload_complete == 2U) &&
              (g_r01_test_sweep_stage >=
#endif
               (SERVO_R01_TEST_STAIRCASE_RANGE_US / SERVO_R01_TEST_STEP_US)) &&
              (endpoint_error_adc <= SERVO_R01_TEST_ENDPOINT_TOLERANCE_ADC))
          {
            uint32_t raw_sample_ms = ADC_Feedback_GetRawSampleMs();
            if (raw_sample_ms != s_r01_test_sweep_last_feedback_ms)
            {
              s_r01_test_sweep_last_feedback_ms = raw_sample_ms;
              if (g_r01_test_sweep_confirm_count < 3U)
                g_r01_test_sweep_confirm_count++;
            }
          }
          else if ((g_r01_test_sweep_result == 1U) &&
#if SERVO_R01_TEST_PRELOAD_HOLD_MS == 0U
                   1U)
#else
                   (s_r01_test_preload_complete == 2U))
#endif
          {
            g_r01_test_sweep_confirm_count = 0U;
            s_r01_test_sweep_last_feedback_ms = ADC_Feedback_GetRawSampleMs();
          }
          int32_t return_threshold =
              (SERVO_R01_TEST_POSITION_LIMIT_ADC > 16U) ?
              (int32_t)(SERVO_R01_TEST_POSITION_LIMIT_ADC - 16U) :
              (int32_t)SERVO_R01_TEST_POSITION_LIMIT_ADC;
          /* The staircase shares the production controller's filtered
           * position guard. A single raw ADC spike must not truncate the
           * commanded range before the two-sample raw fault guard can decide. */
          if ((g_r01_test_sweep_result == 1U) &&
              (g_r01_test_sweep_stage >= 1U))
          {
            uint32_t raw_sample_ms = ADC_Feedback_GetRawSampleMs();
            if (raw_sample_ms != s_r01_test_sweep_limit_last_sample_ms)
            {
              s_r01_test_sweep_limit_last_sample_ms = raw_sample_ms;
              if (abs_filtered_displacement >= return_threshold)
              {
                if (s_r01_test_sweep_limit_confirm < 2U)
                  s_r01_test_sweep_limit_confirm++;
              }
              else
              {
                s_r01_test_sweep_limit_confirm = 0U;
              }
              if (s_r01_test_sweep_limit_confirm >= 2U)
              {
                g_r01_test_sweep_limit_trip_filtered_delta_adc =
                    (int16_t)filtered_displacement;
                g_r01_test_sweep_limit_trip_raw_delta_adc =
                    (int16_t)signed_displacement;
                g_r01_test_sweep_limit_trip_sample_ms = raw_sample_ms;
                g_r01_test_sweep_limit_trip_valid = 1U;
                s_r01_test_sweep_limit_confirm = 0U;
                s_r01_test_sweep_return_confirm = 0U;
#if SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT
                /* A position-window breach ends this diagnostic in coast.
                 * Driving back to the anchor can add a second uncontrolled
                 * movement after the first overrun. */
                g_r01_test_sweep_result = 10U;
                g_r01_production_test_active = 0U;
                g_r01_active_test_arm_request = 2U;
                HBridge_Coast();
#else
                g_r01_test_sweep_result = 2U;
#endif
              }
            }
          }
          if (g_r01_test_sweep_result == 2U)
          {
            if ((displacement <= 5) && (abs_filtered_displacement <= 8))
            {
              if (s_r01_test_sweep_return_confirm < 3U)
                s_r01_test_sweep_return_confirm++;
              if (s_r01_test_sweep_return_confirm >= 3U)
              {
                g_r01_test_sweep_result = 3U;
                g_r01_production_test_active = 0U;
                g_r01_active_test_arm_request = 2U;
                HBridge_Coast();
              }
            }
            else
            {
              s_r01_test_sweep_return_confirm = 0U;
            }
          }
        }
#endif
#if SERVO_R01_CENTER_RETURN_TEST
        {
          ServoStatus center_status = Servo_Control_GetStatus();
          uint16_t current = center_status.feedback_adc;
          uint16_t target = g_r01_center_target_adc;
          uint32_t elapsed = (uint32_t)(now_ms - s_r01_production_test_start_ms);
          g_r01_center_live_adc = current;
          if ((uint32_t)current + 12U < g_r01_center_start_adc)
            g_r01_center_result = 4U;
          else if (elapsed >= 1500U && current < (uint16_t)(g_r01_center_start_adc + 8U))
            g_r01_center_result = 3U;
          else if ((current >= (uint16_t)(target - 24U)) &&
                   (current <= (uint16_t)(target + 24U)))
            g_r01_center_result = 2U;
          if (g_r01_center_result != 1U)
          {
            HBridge_Coast();
            g_r01_production_test_active = 0U;
            g_r01_active_test_arm_request = 2U;
          }
        }
#endif
      }
      else
      {
#if SERVO_R01_TEST_STOP_BRAKE_MS > 0U
        if (s_r01_stop_brake_active != 0U)
        {
          if (now_ms != s_r01_stop_brake_update_ms)
          {
            uint16_t brake_feedback = ADC_Feedback_UpdateFiltered();
            int32_t displacement = (int32_t)brake_feedback -
                                   (int32_t)s_r01_test_sweep_filtered_baseline_adc;
            uint32_t brake_elapsed_ms = now_ms - s_r01_stop_brake_start_ms;
            if (displacement < 0) displacement = -displacement;
            s_r01_stop_brake_update_ms = now_ms;
            if ((uint32_t)displacement >= SERVO_R01_TEST_POSITION_LIMIT_ADC)
            {
              s_r01_stop_brake_active = 0U;
              HBridge_Coast();
            }
            else
            {
              r01_stop_velocity_sample();
              if ((brake_elapsed_ms >= SERVO_R01_TEST_STOP_BRAKE_MS) ||
                  ((s_r01_stop_brake_velocity_q4_per_ms *
                    (int32_t)s_r01_stop_brake_direction) <= 2))
              {
                s_r01_stop_brake_active = 0U;
                HBridge_Coast();
              }
              else
              {
                r01_stop_brake_apply();
              }
            }
          }
          /* The H-bridge deadline is the hard cutoff; feedback speed scales
           * the opposing duty and can end the pulse before that deadline. */
        }
        else
        {
          HBridge_Coast();
        }
#else
        HBridge_Coast();
#endif
        /* Keep the filtered position live after the one-shot ends, while the
         * bridge remains coasted. Otherwise post-stop telemetry compares a
         * fresh raw ADC value against a filter frozen at the lock instant. */
#if SERVO_R01_TEST_STOP_BRAKE_MS > 0U
        if (s_r01_stop_brake_active == 0U)
#endif
          (void)ADC_Feedback_UpdateFiltered();
#if SERVO_R01_TEST_STAIRCASE && !SERVO_R01_CENTER_RETURN_TEST
#if !SERVO_R01_TEST_DISABLE_MICRO_TRACE
        if ((g_r01_test_sweep_result == 8U) &&
            ((uint32_t)(now_ms - s_r01_prod_micro_trace_last_ms) >=
             R01_PROD_MICRO_TRACE_INTERVAL_MS) &&
            (g_r01_prod_micro_trace_count < R01_PROD_MICRO_TRACE_SAMPLES))
        {
          uint8_t row = g_r01_prod_micro_trace_count;
          uint32_t elapsed_ms = now_ms - s_r01_production_test_start_ms;
          ServoStatus trace_status = Servo_Control_GetStatus();
          g_r01_prod_micro_trace[row][0] =
              (uint16_t)(((ADC_Feedback_GetRawSampleMs() & 0xFFU) << 8U) |
                         (elapsed_ms & 0xFFU));
          g_r01_prod_micro_trace[row][1] = ADC_Feedback_GetRaw();
          g_r01_prod_micro_trace[row][2] = ADC_Feedback_GetFiltered();
          g_r01_prod_micro_trace[row][3] = (uint16_t)HBridge_GetDuty();
          g_r01_prod_micro_trace[row][4] = ADC_Feedback_GetVddMv();
          s_r01_prod_micro_trace_last_ms = now_ms;
          g_r01_prod_micro_trace_count = row + 1U;
        }
#endif
#endif
      }
#endif /* SERVO_R01_TOUCH_JOG_TEST */
#endif /* SERVO_R01_LCD_ONLY_TEST */
#else
      Servo_Control_Update1ms();
#endif
    }

#if !SERVO_R01_PRODUCTION_LOOP_TEST
    TJC_LCDM_Process();
#endif
#if SERVO_R01_PRODUCTION_LOOP_TEST
#if SERVO_R01_LCD_ONLY_TEST
    {
      uint16_t feedback = ADC_Feedback_GetRaw();
      uint16_t target = Servo_Control_MapPulseToAdc(test_pulse_us);
      int16_t error = (int16_t)((int32_t)target - (int32_t)feedback);
      uint16_t in1, in2, in3, in4;
      HBridge_GetInputDutyPermille(&in1, &in2, &in3, &in4);
      TJC_LCDM_ShowR01Status(test_pulse_us, feedback, target, error,
                             in3, in4, in1, in2,
                             g_r01_production_test_active);
    }
#else
    {
#if SERVO_R01_TOUCH_JOG_TEST
      uint16_t feedback = ADC_Feedback_GetRaw();
      uint16_t target = s_r01_touch_jog_anchor_adc;
      int16_t error = (int16_t)((int32_t)feedback - (int32_t)target);
      uint16_t in1, in2, in3, in4;
      HBridge_GetInputDutyPermille(&in1, &in2, &in3, &in4);
      /* LCDM UART writes can block the main loop long enough to invalidate
       * the velocity sample during a short jog. Publish the final values
       * immediately after the bounded move has coasted. */
      if ((g_r01_production_test_active == 0U) &&
          (s_r01_touch_jog_trace_active == 0U))
      {
        TJC_LCDM_ShowR01Status(Servo_Control_MapAdcToPulse(feedback),
                               feedback, target, error,
                               in3, in4, in1, in2, 0U);
      }
#else
      ServoStatus status = Servo_Control_GetStatus();
      uint16_t in1, in2, in3, in4;
      HBridge_GetInputDutyPermille(&in1, &in2, &in3, &in4);
      if (g_r01_production_test_active == 0U)
      {
#if SERVO_ADC_SUBSAMPLE_DIAGNOSTIC
        if (g_r01_adc_pause_lcd_refresh == 0U)
#endif
        TJC_LCDM_ShowR01Status(test_pulse_us, status.feedback_adc,
                               status.target_adc, status.error_adc,
                               in3, in4, in1, in2, 0U);
      }
#endif
    }
#endif
#endif
    Board_StatusHeartbeat();
  }
}

void APP_ErrorHandler(void)
{
  /* 任何初始化或外设错误都先关闭马达，防止异常状态驱动 H 桥。 */
  HBridge_Coast();
  Board_StatusError();
  while (1)
  {
  }
}
