#include "servo_control.h"
#include "servo_adaptive.h"
#include "adc_feedback.h"
#include "hbridge.h"
#include "pwm_input.h"
#include "servo_params.h"
#include "servo_adc_rail_guard.h"
#include "r01_raw_prebrake_vote.h"
#include "r01_breakaway_pulse.h"

#ifndef SERVO_ENABLE_LCDM_PRODUCTION_PHASE
#define SERVO_ENABLE_LCDM_PRODUCTION_PHASE 0
#endif
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
#if !defined(SERVO_PRODUCTION_LCDM) || (SERVO_PRODUCTION_LCDM != 1)
#error Production feedback phase requires SERVO_PRODUCTION_LCDM=1
#endif
#include "lcdm_production_motion.h"
#include "lcdm_raw_velocity_guard.h"
static LcdmProductionMotionState s_lcdm_production_motion;
static LcdmRawVelocityGuard s_lcdm_raw_velocity_guard;
#endif

static ServoAdcRailGuardState s_adc_rail_guard;

#ifndef SERVO_R01_PRODUCTION_LOOP_TEST
#define SERVO_R01_PRODUCTION_LOOP_TEST 0
#endif
#ifndef SERVO_R01_EXPLICIT_ARM
#define SERVO_R01_EXPLICIT_ARM 0
#endif
#ifndef SERVO_R01_TEST_STAIRCASE
#define SERVO_R01_TEST_STAIRCASE 0
#endif
#ifndef SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS
#define SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS 0
#endif
#ifndef SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
#define SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY 0
#endif
#ifndef SERVO_R01_TEST_PRELOAD_STEP_US
#define SERVO_R01_TEST_PRELOAD_STEP_US 0
#endif
#ifndef SERVO_R01_TEST_PRELOAD_HOLD_MS
#define SERVO_R01_TEST_PRELOAD_HOLD_MS 0U
#endif
#ifndef SERVO_R01_TEST_DIRECT_PREHOLD_MS
#define SERVO_R01_TEST_DIRECT_PREHOLD_MS 250U
#endif
#ifndef SERVO_R01_TEST_MICRO_COUNTERDRIVE_MS
#define SERVO_R01_TEST_MICRO_COUNTERDRIVE_MS 0U
#endif
#ifndef SERVO_R01_CENTER_RETURN_TEST
#define SERVO_R01_CENTER_RETURN_TEST 0
#endif
#ifndef SERVO_R01_TEST_MAX_DUTY
#define SERVO_R01_TEST_MAX_DUTY 40
#endif
#ifndef SERVO_R01_TEST_COUNTERDRIVE_DUTY
#define SERVO_R01_TEST_COUNTERDRIVE_DUTY 220U
#endif
#ifndef SERVO_R01_TEST_DEADBAND_COUNT
#define SERVO_R01_TEST_DEADBAND_COUNT 0U
#endif
#ifndef SERVO_R01_TEST_CLOSE_BOOST_DUTY
#define SERVO_R01_TEST_CLOSE_BOOST_DUTY 0U
#endif
#ifndef SERVO_R01_TEST_PRELOAD_FORCE_RAMP
#define SERVO_R01_TEST_PRELOAD_FORCE_RAMP 0
#endif
#ifndef SERVO_R01_TEST_MICRO_KICK_MS
#define SERVO_R01_TEST_MICRO_KICK_MS 0U
#endif
#ifndef SERVO_R01_TEST_DIRECT_MICRO_WINDOW_MS
#define SERVO_R01_TEST_DIRECT_MICRO_WINDOW_MS 60U
#endif
#ifndef SERVO_R01_TEST_MICRO_PREBRAKE_LEAD_ADC
#define SERVO_R01_TEST_MICRO_PREBRAKE_LEAD_ADC 3U
#endif
#if SERVO_R01_TEST_MICRO_KICK_MS > 10U
#error R01 diagnostic micro kick must not exceed 10 ms
#endif
#if SERVO_R01_TEST_DIRECT_MICRO_WINDOW_MS < 60U || SERVO_R01_TEST_DIRECT_MICRO_WINDOW_MS > 250U
#error R01 direct microstep test window must be 60..250 ms
#endif
#if SERVO_R01_TEST_MICRO_PREBRAKE_LEAD_ADC > 16U
#error R01 diagnostic micro prebrake lead must not exceed 16 ADC counts
#endif
#ifndef SERVO_R01_TEST_ACTIVE_BRAKE_LEAD_ADC
#define SERVO_R01_TEST_ACTIVE_BRAKE_LEAD_ADC 0U
#endif
#ifndef SERVO_R01_TEST_ACTIVE_BRAKE_DUTY
#define SERVO_R01_TEST_ACTIVE_BRAKE_DUTY 0U
#endif
#if SERVO_R01_TEST_COUNTERDRIVE_DUTY > 220U
#error R01 diagnostic counterdrive duty must not exceed 220 permille
#endif
#if SERVO_R01_TEST_DEADBAND_COUNT > 8U
#error R01 diagnostic deadband override must not exceed 8 ADC counts
#endif
#if SERVO_R01_TEST_CLOSE_BOOST_DUTY > 500U
#error R01 diagnostic close boost must not exceed 500 permille
#endif
#if SERVO_R01_TEST_CLOSE_BOOST_DUTY > 240U && \
    !(SERVO_R01_EXPLICIT_ARM && SERVO_R01_PRODUCTION_LOOP_TEST && \
      SERVO_R01_TEST_STAIRCASE && SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT && \
      SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION && \
      SERVO_R01_TEST_STAIRCASE_RANGE_US <= 20U && \
      SERVO_R01_TEST_POSITION_LIMIT_ADC <= 24U && \
      SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC > 0U && \
      SERVO_R01_TEST_TIMEOUT_MS <= 6000U) && \
    !(SERVO_R01_EXPLICIT_ARM && SERVO_R01_PRODUCTION_LOOP_TEST && \
      SERVO_R01_TEST_STAIRCASE && SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT && \
      !SERVO_R01_TEST_STAIRCASE_STOP_ON_MOTION && \
      SERVO_R01_TEST_STAIRCASE_RANGE_US <= 120U && \
      SERVO_R01_TEST_POSITION_LIMIT_ADC <= 212U && \
      SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC > 0U && \
      SERVO_R01_TEST_TIMEOUT_MS <= 6000U) && \
    !(SERVO_R01_EXPLICIT_ARM && SERVO_R01_PRODUCTION_LOOP_TEST && \
      SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && \
      SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U && \
      SERVO_R01_TEST_STEP_US >= -3 && SERVO_R01_TEST_STEP_US <= 3 && \
      SERVO_R01_TEST_STEP_US != 0 && \
      SERVO_R01_TEST_POSITION_LIMIT_ADC <= 32U && \
      SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC > 0U && \
      SERVO_R01_TEST_MAX_DUTY <= 500U && \
      SERVO_R01_TEST_TIMEOUT_MS <= 6000U)
#error R01 close boost above 240 permille requires guarded clearance or absolute-anchor course staircase
#endif
#if SERVO_R01_TEST_ACTIVE_BRAKE_LEAD_ADC > 64U
#error R01 diagnostic active-brake lead must not exceed 64 ADC counts
#endif
#if SERVO_R01_TEST_ACTIVE_BRAKE_DUTY > 220U
#error R01 diagnostic active-brake duty must not exceed 220 permille
#endif
#ifndef SERVO_R01_TEST_POSITION_LIMIT_ADC
#define SERVO_R01_TEST_POSITION_LIMIT_ADC 16U
#endif
#ifndef SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC
#define SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC 0U
#endif
#ifndef SERVO_R01_TEST_FIXED_FEEDBACK_ORIGIN
#define SERVO_R01_TEST_FIXED_FEEDBACK_ORIGIN 0
#endif
#ifndef SERVO_R01_TEST_RAW_GUARD_FILTER_MARGIN_ADC
#define SERVO_R01_TEST_RAW_GUARD_FILTER_MARGIN_ADC 8U
#endif
#ifndef SERVO_R01_TEST_ANCHOR_PULSE_US
#define SERVO_R01_TEST_ANCHOR_PULSE_US 1500U
#endif
#ifndef SERVO_R01_TEST_REVERSE_PAUSE_MS
#define SERVO_R01_TEST_REVERSE_PAUSE_MS 4U
#endif
#if SERVO_R01_TEST_REVERSE_PAUSE_MS > 8U
#error R01 diagnostic reversal pause must be in 0..8 ms
#endif
#if SERVO_R01_TEST_ANCHOR_PULSE_US < 600U || SERVO_R01_TEST_ANCHOR_PULSE_US > 2400U
#error R01 diagnostic anchor pulse must be in the 600..2400 us normal operating range
#endif
#if SERVO_R01_TEST_POSITION_LIMIT_ADC == 0U || SERVO_R01_TEST_POSITION_LIMIT_ADC > 300U
#error R01 test displacement limit must be 1..300 ADC counts
#endif
#if SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC > 4095U
#error R01 absolute anchor must be 0..4095 ADC counts
#endif
#if SERVO_R01_TEST_MICRO_COUNTERDRIVE_MS > 8U
#error R01 diagnostic micro counter-drive override must be 0..8 ms
#endif
#include "servo_stability_timer.h"
#include "py32f0xx_hal.h"

#define SERVO_HOLD_SETTLE_MAX_VELOCITY_Q4 36U
#define SERVO_HOLD_SETTLE_MAX_SAMPLE_GAP_MS 4U

static ServoStatus s_status;
static uint16_t s_last_feedback;
static uint16_t s_velocity_last_feedback;
static uint32_t s_velocity_last_time_ms;
static uint8_t s_velocity_seeded;
static uint8_t s_velocity_input_was_valid;
static uint16_t s_ramped_target;
static uint8_t s_target_seeded;
static uint8_t s_startup_done;
static uint8_t s_startup_ramping;
static uint16_t s_input_stable_count;
static uint16_t s_adc_stable_count;
static uint16_t s_prev_startup_input;
static uint16_t s_prev_startup_feedback;
static uint8_t s_hold_active;
static uint32_t s_hold_enter_ms;
static ServoStabilityTimer s_hold_settle_timer;
static uint32_t s_hold_settle_last_ms;
static uint16_t s_hold_settle_target_adc;
static int8_t s_last_drive_dir;
static int8_t s_reverse_pending_dir;
static uint32_t s_startup_until_ms;
static uint32_t s_reverse_pause_until_ms;
static uint32_t s_reverse_brake_until_ms;
static uint32_t s_stall_ms;
static uint32_t s_recover_until_ms;
#if BOARD_TSSOP20_DEBUG_PINS
static uint16_t s_breakaway_command_us;
static uint16_t s_breakaway_origin_adc;
static uint32_t s_breakaway_start_ms;
static bool s_breakaway_available;
static bool s_breakaway_fine;
static int8_t s_breakaway_direction;
static uint8_t s_breakaway_motion_samples;
static uint32_t s_r01_close_pulse_start_ms;
static uint16_t s_r01_close_pulse_target_adc;
static bool s_r01_close_pulse_active;
#if SERVO_R01_PRODUCTION_LOOP_TEST
static bool s_r01_short_kick_used;
static uint32_t s_r01_short_kick_start_ms;
#endif
static uint16_t s_precoast_target_adc;
static uint16_t s_precoast_origin_adc;
static uint16_t s_precoast_velocity_adc;
static uint32_t s_precoast_velocity_ms;
static uint32_t s_precoast_until_ms;
static int16_t s_precoast_velocity_q4;
static bool s_precoast_used;
static bool s_r01_test_active_brake_used;
static bool s_r01_test_active_brake_on;
static int8_t s_r01_test_active_brake_motion_dir;
static uint8_t s_r01_test_active_brake_slow_samples;
static uint32_t s_r01_test_active_brake_last_sample_ms;
#endif

#if SERVO_R01_PRODUCTION_LOOP_TEST
extern volatile uint8_t g_r01_production_test_active;
extern volatile uint32_t g_r01_active_test_arm_request;
extern volatile uint8_t g_r01_test_preload_motion_confirmed;
extern volatile uint8_t g_r01_test_preload_micro_ready;
#if SERVO_R01_TEST_STAIRCASE
extern volatile uint8_t g_r01_test_sweep_stage;
extern volatile uint8_t g_r01_test_sweep_result;
#ifndef SERVO_R01_TEST_STAIRCASE_RANGE_US
#define SERVO_R01_TEST_STAIRCASE_RANGE_US 50U
#endif
#endif
static int16_t s_r01_prod_center_offset_adc;
static uint16_t s_r01_prod_anchor_feedback_adc;
static uint16_t s_r01_prod_anchor_raw_adc;
static uint8_t s_r01_prod_anchor_seeded;
#if SERVO_R01_TEST_PRELOAD_FORCE_RAMP
static uint32_t s_r01_prod_test_start_ms;
#endif
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U
static uint8_t s_r01_diag_preload_active;
#endif
static uint8_t s_r01_prod_lock_telemetry_captured;
static uint8_t s_r01_prod_raw_guard_samples;
static uint32_t s_r01_prod_raw_guard_last_sample_ms;
static uint8_t s_r01_prod_guard_brake_reason;
volatile uint8_t g_r01_prod_motion_locked;
volatile uint8_t g_r01_prod_motion_lock_reason;
volatile uint16_t g_r01_prod_max_displacement_adc;
volatile int16_t g_r01_prod_signed_displacement_adc;
volatile uint16_t g_r01_prod_anchor_raw_adc;
volatile uint16_t g_r01_prod_max_raw_displacement_adc;
volatile int16_t g_r01_prod_raw_displacement_adc;
volatile uint32_t g_r01_prod_lock_time_ms;
volatile uint16_t g_r01_prod_lock_input_us;
volatile uint16_t g_r01_prod_lock_feedback_adc;
volatile uint16_t g_r01_prod_lock_raw_adc;
volatile uint16_t g_r01_prod_lock_target_adc;
volatile int16_t g_r01_prod_lock_error_adc;
volatile int16_t g_r01_prod_lock_bridge_duty;
volatile uint16_t g_r01_prod_anchor_adc;
__attribute__((used)) volatile uint16_t g_r01_prod_precoast_adc;
__attribute__((used)) volatile int16_t g_r01_prod_precoast_velocity_q4;
__attribute__((used)) volatile uint16_t g_r01_prod_fine_pwm_samples;
__attribute__((used)) volatile uint16_t g_r01_prod_fine_pwm_longest_ms;
__attribute__((used)) volatile uint8_t g_r01_prod_fine_exit;
__attribute__((used)) volatile uint8_t g_r01_prod_micro_motion_seen;
__attribute__((used)) volatile uint8_t g_r01_prod_micro_motion_samples;
static uint32_t s_r01_prod_fine_pwm_last_ms;
static uint16_t s_r01_prod_fine_pwm_run_ms;
#if BOARD_TSSOP20_DEBUG_PINS
static uint16_t s_r01_micro_reference_us;
static uint16_t s_r01_micro_start_feedback;
static uint16_t s_r01_micro_start_raw;
static uint32_t s_r01_micro_start_ms;
static uint32_t s_r01_micro_motion_seen_ms;
static uint32_t s_r01_micro_last_feedback_sample_ms;
static uint32_t s_r01_micro_brake_start_ms;
static int8_t s_r01_micro_direction;
static int8_t s_r01_micro_request_dir;
static uint32_t s_r01_micro_request_ms;
static uint8_t s_r01_micro_phase;
static uint8_t s_r01_micro_motion_seen;
static uint8_t s_r01_micro_arrival_samples;
static R01RawPrebrakeVote s_r01_micro_prebrake_vote;
static R01RawMotionVote s_r01_micro_raw_motion_vote;
static uint16_t s_r01_raw_anchor_samples[3];
static uint8_t s_r01_raw_anchor_count;
static uint8_t s_r01_raw_anchor_next;
static uint32_t s_r01_raw_anchor_sample_ms;
__attribute__((used)) volatile uint16_t g_r01_prod_micro_first_pwm_us;
static uint8_t s_r01_micro_motion_samples;

static void R01RawAnchor_Update(void)
{
  uint32_t sample_ms = ADC_Feedback_GetRawSampleMs();
  if (sample_ms == s_r01_raw_anchor_sample_ms)
  {
    return;
  }
  s_r01_raw_anchor_sample_ms = sample_ms;
  s_r01_raw_anchor_samples[s_r01_raw_anchor_next] = ADC_Feedback_GetRaw();
  s_r01_raw_anchor_next = (uint8_t)((s_r01_raw_anchor_next + 1U) % 3U);
  if (s_r01_raw_anchor_count < 3U)
  {
    s_r01_raw_anchor_count++;
  }
}

static uint16_t R01RawAnchor_Get(void)
{
  if (s_r01_raw_anchor_count < 3U)
  {
    return ADC_Feedback_GetRaw();
  }
  return R01RawMedian3(s_r01_raw_anchor_samples[0],
                       s_r01_raw_anchor_samples[1],
                       s_r01_raw_anchor_samples[2]);
}
#endif
volatile int16_t g_r01_prod_center_offset_adc;
volatile uint32_t g_r01_prod_nonzero_duty_count;
volatile uint16_t g_r01_prod_max_abs_duty;
volatile uint16_t g_r01_prod_feedback_min = 0xFFFFU;
volatile uint16_t g_r01_prod_feedback_max;
volatile int16_t g_r01_prod_last_duty;
#endif

/* 小工具函数：限制参数或控制量范围，避免异常参数导致溢出输出。 */
static int16_t clamp_i16(int32_t value, int16_t min_value, int16_t max_value)
{
  if (value < min_value)
  {
    return min_value;
  }
  if (value > max_value)
  {
    return max_value;
  }
  return (int16_t)value;
}

static uint16_t abs_i16(int16_t value)
{
  return (value < 0) ? (uint16_t)(-value) : (uint16_t)value;
}

static bool time_before(uint32_t now_ms, uint32_t deadline_ms)
{
  return ((int32_t)(now_ms - deadline_ms) < 0);
}

static bool startup_ready(const ServoParams *params,
                          bool input_valid,
                          uint16_t input_us,
                          uint16_t feedback,
                          uint32_t now_ms)
{
  uint16_t input_delta = (input_us > s_prev_startup_input) ?
                         (uint16_t)(input_us - s_prev_startup_input) :
                         (uint16_t)(s_prev_startup_input - input_us);
  uint16_t feedback_delta = (feedback > s_prev_startup_feedback) ?
                            (uint16_t)(feedback - s_prev_startup_feedback) :
                            (uint16_t)(s_prev_startup_feedback - feedback);

  if (time_before(now_ms, s_startup_until_ms))
  {
    s_prev_startup_input = input_us;
    s_prev_startup_feedback = feedback;
    return false;
  }

  if (params->startup_input_stable_count == 0U)
  {
    s_input_stable_count = 0U;
  }
  else if (!input_valid)
  {
    s_input_stable_count = 0U;
  }
  else if (input_delta <= params->startup_input_stable_us)
  {
    if (s_input_stable_count < params->startup_input_stable_count)
    {
      s_input_stable_count++;
    }
  }
  else
  {
    s_input_stable_count = 1U;
  }

  if (params->startup_adc_stable_count == 0U)
  {
    s_adc_stable_count = 0U;
  }
  else if (feedback_delta <= params->startup_adc_stable_band_count)
  {
    if (s_adc_stable_count < params->startup_adc_stable_count)
    {
      s_adc_stable_count++;
    }
  }
  else
  {
    s_adc_stable_count = 1U;
  }

  s_prev_startup_input = input_us;
  s_prev_startup_feedback = feedback;

  return ((params->startup_input_stable_count == 0U) ||
          (s_input_stable_count >= params->startup_input_stable_count)) &&
         ((params->startup_adc_stable_count == 0U) ||
          (s_adc_stable_count >= params->startup_adc_stable_count));
}

static void apply_hold_output(const ServoParams *params, uint32_t now_ms)
{
  if (params->hold_mode == SERVO_HOLD_MODE_BRAKE)
  {
    HBridge_Brake();
  }
  else if ((params->hold_mode == SERVO_HOLD_MODE_BRAKE_THEN_COAST) &&
           ((uint32_t)(now_ms - s_hold_enter_ms) < params->hold_brake_time_ms))
  {
    HBridge_Brake();
  }
  else
  {
    HBridge_Coast();
  }
}

static int16_t apply_r01_reverse_brake(int8_t direction)
{
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    BOARD_TSSOP20_DEBUG_PINS
  uint16_t brake_cap = SERVO_R01_TEST_COUNTERDRIVE_DUTY;
  if (brake_cap > SERVO_R01_TEST_MAX_DUTY)
  {
    brake_cap = SERVO_R01_TEST_MAX_DUTY;
  }
  if ((direction == 0) || (brake_cap == 0U))
  {
    HBridge_Coast();
    return 0;
  }
  int16_t brake_duty = (int16_t)((int16_t)brake_cap * direction);
  HBridge_SetSignedDuty(brake_duty);
  return brake_duty;
#else
  (void)direction;
  HBridge_Brake();
  return 0;
#endif
}

uint16_t Servo_Control_MapPulseToAdc(uint16_t pulse_us)
{
  const ServoParams *params = Servo_Params_Get();
  /* 把 KC9806 类似的 Neutral/Left Range/Right Range 全部合成到 ADC 目标端点。 */
  int32_t left_adc = (int32_t)params->adc_min_count - params->left_range_count +
                     params->neutral_offset_count;
  int32_t center_adc = (int32_t)params->adc_center_count + params->neutral_offset_count;
  int32_t right_adc = (int32_t)params->adc_max_count + params->right_range_count +
                      params->neutral_offset_count;

  left_adc = clamp_i16(left_adc, 0, 4095);
  center_adc = clamp_i16(center_adc, 0, 4095);
  right_adc = clamp_i16(right_adc, 0, 4095);

  if (pulse_us <= params->pulse_lower_us)
  {
    return (uint16_t)left_adc;
  }
  if (pulse_us >= params->pulse_high_us)
  {
    return (uint16_t)right_adc;
  }

  int32_t target;
  /* 以中位为分界做左右两段线性映射，便于分别调左右行程。 */
  if (pulse_us <= params->pulse_center_us)
  {
    uint32_t us_span = params->pulse_center_us - params->pulse_lower_us;
    uint32_t us_offset = pulse_us - params->pulse_lower_us;
    target = left_adc + (((center_adc - left_adc) * (int32_t)us_offset) / (int32_t)us_span);
  }
  else
  {
    uint32_t us_span = params->pulse_high_us - params->pulse_center_us;
    uint32_t us_offset = pulse_us - params->pulse_center_us;
    target = center_adc + (((right_adc - center_adc) * (int32_t)us_offset) / (int32_t)us_span);
  }

  if (Servo_Params_FlagEnabled(SERVO_PARAM_FLAG_INVERTER) ||
      Servo_Params_FlagEnabled(SERVO_PARAM_FLAG_POT_REVERSE))
  {
    /* 方向反转不改 H 桥接线，只把目标位置镜像到相反方向。 */
    target = left_adc + right_adc - target;
  }

  return (uint16_t)clamp_i16(target, 0, 4095);
}

uint16_t Servo_Control_MapAdcToPulse(uint16_t adc_count)
{
  const ServoParams *params = Servo_Params_Get();
  uint16_t adc_low = Servo_Control_MapPulseToAdc(params->pulse_lower_us);
  uint16_t adc_mid = Servo_Control_MapPulseToAdc(params->pulse_center_us);
  uint16_t adc_high = Servo_Control_MapPulseToAdc(params->pulse_high_us);
  bool increasing = (adc_high >= adc_low);
  int32_t pulse_start;
  int32_t pulse_end;
  int32_t adc_start;
  int32_t adc_end;
  int32_t mapped_pulse;

  if (increasing)
  {
    if (adc_count < adc_low) adc_count = adc_low;
    if (adc_count > adc_high) adc_count = adc_high;
  }
  else
  {
    if (adc_count > adc_low) adc_count = adc_low;
    if (adc_count < adc_high) adc_count = adc_high;
  }

  if ((increasing && (adc_count <= adc_mid)) ||
      (!increasing && (adc_count >= adc_mid)))
  {
    pulse_start = params->pulse_lower_us;
    pulse_end = params->pulse_center_us;
    adc_start = adc_low;
    adc_end = adc_mid;
  }
  else
  {
    pulse_start = params->pulse_center_us;
    pulse_end = params->pulse_high_us;
    adc_start = adc_mid;
    adc_end = adc_high;
  }

  if (adc_end == adc_start)
  {
    return params->pulse_center_us;
  }

  mapped_pulse = pulse_start +
                 (((int32_t)adc_count - adc_start) *
                  (pulse_end - pulse_start)) /
                 (adc_end - adc_start);
  if (mapped_pulse < params->pulse_lower_us)
    mapped_pulse = params->pulse_lower_us;
  if (mapped_pulse > params->pulse_high_us)
    mapped_pulse = params->pulse_high_us;
  return (uint16_t)mapped_pulse;
}

void Servo_Control_Init(void)
{
  ServoAdcRailGuard_Reset(&s_adc_rail_guard);
  /* 控制状态从无信号开始；目标先用中位，避免上电瞬间误冲。 */
  s_status.state = SERVO_STATE_NO_SIGNAL;
  s_status.input_us = Servo_Params_Get()->pulse_center_us;
  s_status.target_adc = Servo_Params_Get()->adc_center_count;
  s_status.feedback_adc = ADC_Feedback_GetFiltered();
  s_status.error_adc = 0;
  s_status.motor_duty = 0;
  s_status.input_valid = false;
  s_last_feedback = s_status.feedback_adc;
  s_velocity_last_feedback = s_status.feedback_adc;
  s_velocity_last_time_ms = HAL_GetTick();
  s_velocity_seeded = 0U;
  s_velocity_input_was_valid = 0U;
  s_ramped_target = s_status.feedback_adc;
  s_target_seeded = 0U;
  s_startup_done = 0U;
  s_startup_ramping = 0U;
  s_input_stable_count = 0U;
  s_adc_stable_count = 0U;
  s_prev_startup_input = s_status.input_us;
  s_prev_startup_feedback = s_status.feedback_adc;
  s_hold_active = 0U;
  s_hold_enter_ms = HAL_GetTick();
  ServoStabilityTimer_Reset(&s_hold_settle_timer);
  s_hold_settle_last_ms = HAL_GetTick();
  s_hold_settle_target_adc = 0xFFFFU;
  s_last_drive_dir = 0;
  s_reverse_pending_dir = 0;
  s_startup_until_ms = HAL_GetTick() + Servo_Params_Get()->startup_delay_ms;
  s_reverse_pause_until_ms = 0U;
  s_reverse_brake_until_ms = 0U;
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
  LcdmProductionMotion_Reset(&s_lcdm_production_motion);
  LcdmRawVelocityGuard_Reset(&s_lcdm_raw_velocity_guard);
  s_lcdm_production_motion.last_command_us =
      Servo_Params_Get()->pulse_center_us;
  s_lcdm_production_motion.command_seeded = 1U;
#endif
  s_stall_ms = 0U;
  s_recover_until_ms = 0U;
#if BOARD_TSSOP20_DEBUG_PINS
  s_breakaway_command_us = 0U;
  s_breakaway_available = false;
  s_breakaway_fine = false;
  s_breakaway_direction = 0;
  s_breakaway_motion_samples = 0U;
  s_r01_close_pulse_start_ms = 0U;
  s_r01_close_pulse_target_adc = UINT16_MAX;
  s_r01_close_pulse_active = false;
#if SERVO_R01_PRODUCTION_LOOP_TEST
  s_r01_short_kick_used = false;
  s_r01_short_kick_start_ms = 0U;
#endif
  s_precoast_target_adc = UINT16_MAX;
  s_precoast_velocity_ms = 0U;
  s_precoast_until_ms = 0U;
  s_precoast_velocity_q4 = 0;
  s_precoast_used = false;
#endif
#if SERVO_R01_PRODUCTION_LOOP_TEST
  s_r01_prod_anchor_seeded = 0U;
#if SERVO_R01_TEST_PRELOAD_FORCE_RAMP
  s_r01_prod_test_start_ms = HAL_GetTick();
#endif
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U
  s_r01_diag_preload_active = 0U;
#endif
  g_r01_prod_motion_locked = 0U;
  g_r01_prod_motion_lock_reason = 0U;
  g_r01_prod_nonzero_duty_count = 0U;
  g_r01_prod_max_abs_duty = 0U;
  g_r01_prod_feedback_min = UINT16_MAX;
  g_r01_prod_feedback_max = 0U;
  g_r01_prod_last_duty = 0;
  g_r01_prod_precoast_adc = UINT16_MAX;
  g_r01_prod_precoast_velocity_q4 = 0;
  g_r01_prod_fine_pwm_samples = 0U;
  g_r01_prod_fine_pwm_longest_ms = 0U;
  g_r01_prod_fine_exit = 0U;
  s_r01_prod_fine_pwm_last_ms = 0U;
  s_r01_prod_fine_pwm_run_ms = 0U;
#if BOARD_TSSOP20_DEBUG_PINS
  s_r01_micro_reference_us = 0U;
  s_r01_micro_start_feedback = 0U;
  s_r01_micro_start_raw = 0U;
  s_r01_raw_anchor_samples[0] = 0U;
  s_r01_raw_anchor_samples[1] = 0U;
  s_r01_raw_anchor_samples[2] = 0U;
  s_r01_raw_anchor_count = 0U;
  s_r01_raw_anchor_next = 0U;
  s_r01_raw_anchor_sample_ms = 0U;
  s_r01_micro_direction = 0;
  s_r01_micro_request_dir = 0;
  s_r01_micro_phase = 0U;
  s_r01_micro_motion_seen = 0U;
  s_r01_micro_motion_seen_ms = 0U;
  s_r01_micro_arrival_samples = 0U;
  R01RawPrebrakeVote_Reset(&s_r01_micro_prebrake_vote);
  R01RawMotionVote_Reset(&s_r01_micro_raw_motion_vote);
  s_r01_micro_brake_start_ms = 0U;
  s_r01_micro_last_feedback_sample_ms = 0U;
  g_r01_prod_micro_first_pwm_us = 0U;
  s_r01_micro_motion_samples = 0U;
#endif
#endif
  /* 驱动频率属于可调参数，不同马达可能对噪声和效率有不同表现。 */
  HBridge_SetFrequency(Servo_Params_Get()->drive_frequency_hz);
}

void Servo_Control_Update1ms(void)
{
  const ServoParams *params = Servo_Params_Get();
  uint16_t control_max_duty = params->max_duty;
  bool input_valid = PWM_Input_IsFresh();
  uint16_t input_us = PWM_Input_GetCommandUs();
  uint16_t feedback = ADC_Feedback_UpdateFiltered();
  uint16_t target = Servo_Control_MapPulseToAdc(input_us);
  uint16_t effective_target = target;
  int16_t error;
  int16_t duty = 0;
  uint32_t now_ms = HAL_GetTick();
  uint32_t hold_dt_ms = now_ms - s_hold_settle_last_ms;
  uint32_t adc_span = params->adc_max_count - params->adc_min_count;
  uint32_t us_span = params->pulse_high_us - params->pulse_lower_us;
  uint16_t deadband_count = params->deadband_count_min;
  uint16_t hold_limit;
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
  LcdmProductionMotionOutput production_motion_output = {
    LCDM_MOTION_PHASE_COAST, 0, false, false
  };
#endif
#if SERVO_R01_TEST_PRELOAD_FORCE_RAMP
  uint16_t preload_force_duty = 0U;
#endif

#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    SERVO_R01_TEST_STAIRCASE && !SERVO_R01_CENTER_RETURN_TEST && \
    BOARD_TSSOP20_DEBUG_PINS
  /* In the explicitly armed, position-guarded target staircase, honor its
   * requested test ceiling in the controller itself. The final H-bridge
   * clamp alone cannot raise a lower persistent max_duty parameter. */
  if (g_r01_production_test_active != 0U &&
      SERVO_R01_TEST_MAX_DUTY > control_max_duty)
  {
    control_max_duty = SERVO_R01_TEST_MAX_DUTY;
  }
#endif

#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && \
    SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U && \
    SERVO_R01_TEST_POSITION_LIMIT_ADC <= 32 && \
    SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC > 0U && \
    SERVO_R01_TEST_TIMEOUT_MS <= 6000U && BOARD_TSSOP20_DEBUG_PINS
  /* A preloaded direct-micro characterization may raise the controller cap
   * only inside its absolute 32-count window and explicit one-shot timeout.
   * Product operation and unpreloaded microsteps keep params->max_duty. */
  if (g_r01_production_test_active != 0U &&
      SERVO_R01_TEST_MAX_DUTY > control_max_duty)
  {
    control_max_duty = SERVO_R01_TEST_MAX_DUTY;
  }
#endif

#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    SERVO_R01_TEST_PRELOAD_FORCE_RAMP && SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && \
    SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U && BOARD_TSSOP20_DEBUG_PINS
  if (g_r01_production_test_active != 0U)
  {
    uint32_t elapsed_ms = (uint32_t)(now_ms - s_r01_prod_test_start_ms);
    uint32_t preload_ms = (elapsed_ms > SERVO_R01_TEST_DIRECT_PREHOLD_MS) ?
        elapsed_ms - SERVO_R01_TEST_DIRECT_PREHOLD_MS : 0U;
    if (elapsed_ms >= SERVO_R01_TEST_DIRECT_PREHOLD_MS &&
        preload_ms < SERVO_R01_TEST_PRELOAD_HOLD_MS)
    {
      /* Increase same-direction take-up force in 200 ms, 50-permille stages.
       * The fresh-sample motion gate still blocks the following microstep. */
      uint32_t stage = preload_ms / 200U;
      uint32_t force = 400U + stage * 50U;
      if (force > SERVO_R01_TEST_MAX_DUTY) force = SERVO_R01_TEST_MAX_DUTY;
      preload_force_duty = (uint16_t)force;
      control_max_duty = preload_force_duty;
    }
  }
#endif

  s_hold_settle_last_ms = now_ms;

#if SERVO_R01_PRODUCTION_LOOP_TEST && BOARD_TSSOP20_DEBUG_PINS
  R01RawAnchor_Update();
#endif

  /* Dead Band 用 us 表示更贴近调试软件；运行时换算成 ADC count。 */
  if (us_span > 0U)
  {
    uint32_t converted = (adc_span * params->deadband_us) / us_span;
    if (converted > deadband_count)
    {
      deadband_count = (uint16_t)converted;
    }
  }
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    BOARD_TSSOP20_DEBUG_PINS
  /* Explicitly armed diagnostics may probe a narrower stop band. Production
   * defaults remain unchanged; this is needed to test the 0..1 ADC criterion. */
  if (SERVO_R01_TEST_DEADBAND_COUNT > 0U)
  {
    deadband_count = SERVO_R01_TEST_DEADBAND_COUNT;
  }
#endif

  if (s_target_seeded == 0U)
  {
    /* 第一次进入闭环时以当前位置作为软启动起点，减少上电冲击。 */
    s_ramped_target = feedback;
    s_target_seeded = 1U;
  }

  s_status.input_valid = input_valid;
  s_status.input_us = input_us;
  s_status.feedback_adc = feedback;

#if BOARD_TSSOP20_DEBUG_PINS
  if (ADC_Feedback_IsVddBelow(params->vdd_nominal_mv,
                              params->vdd_warn_drop_mv, 100U))
  {
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
    LcdmProductionMotion_Reset(&s_lcdm_production_motion);
    LcdmRawVelocityGuard_Reset(&s_lcdm_raw_velocity_guard);
    s_lcdm_production_motion.last_command_us = input_us;
    s_lcdm_production_motion.command_seeded = 1U;
#endif
    /* Do not learn or keep holding a learned output while the supply is low. */
    Servo_Adaptive_Update(now_ms, 0, 0, false);
    HBridge_Coast();
    s_status.state = SERVO_STATE_VDD_LOW;
    s_status.target_adc = feedback;
    s_status.error_adc = 0;
    s_status.motor_duty = 0;
    s_hold_active = 0U;
    ServoStabilityTimer_Reset(&s_hold_settle_timer);
    return;
  }
#endif

#if BOARD_TSSOP20_DEBUG_PINS
  ServoAdcRailGuardResult adc_guard_result = ServoAdcRailGuard_Update(
      &s_adc_rail_guard, now_ms, ADC_Feedback_GetRaw(),
      ADC_Feedback_GetRawSampleMs());
  if (adc_guard_result != SERVO_ADC_RAIL_OK)
  {
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
    LcdmProductionMotion_Reset(&s_lcdm_production_motion);
    s_lcdm_production_motion.last_command_us = input_us;
    s_lcdm_production_motion.command_seeded = 1U;
#endif
    Servo_Adaptive_Update(now_ms, 0, 0, false);
    s_velocity_seeded = 0U;
    s_velocity_input_was_valid = 0U;
    HBridge_Coast();
    s_status.state = SERVO_STATE_ADC_FAULT;
    s_status.target_adc = feedback;
    s_status.error_adc = 0;
    s_status.motor_duty = 0;
    s_hold_active = 0U;
    ServoStabilityTimer_Reset(&s_hold_settle_timer);
    return;
  }
#endif

  if (s_startup_done == 0U)
  {
    if (!startup_ready(params, input_valid, input_us, feedback, now_ms))
    {
      /* 上电阶段先等待 PWM 和 ADC 稳定，避免旧样机出现的上电乱跑。 */
      HBridge_Coast();
      s_ramped_target = feedback;
      s_status.state = SERVO_STATE_NO_SIGNAL;
      s_status.target_adc = feedback;
      s_status.error_adc = 0;
      s_status.motor_duty = 0;
      ServoStabilityTimer_Reset(&s_hold_settle_timer);
      return;
    }

    s_startup_done = 1U;
    s_startup_ramping = (params->startup_step_count > 0U) ? 1U : 0U;
    s_ramped_target = feedback;
  }

  int32_t velocity_q4 = 0;
  bool velocity_valid = false;
  if ((s_velocity_seeded == 0U) ||
      ((input_valid != false) && (s_velocity_input_was_valid == 0U)))
  {
    /* 输入恢复首帧只重建速度基准，避免把失联期间位移当成瞬时速度。 */
    s_velocity_last_feedback = feedback;
    s_velocity_last_time_ms = now_ms;
    s_velocity_seeded = 1U;
  }
  else
  {
    uint32_t dt_ms = now_ms - s_velocity_last_time_ms;
    if (dt_ms != 0U)
    {
      if (dt_ms <= SERVO_ADAPTIVE_MAX_SAMPLE_GAP_MS)
      {
        velocity_q4 = (((int32_t)feedback - (int32_t)s_velocity_last_feedback) * 16) /
                      (int32_t)dt_ms;
        velocity_valid = true;
      }
      /* A long gap reseeds the baseline without teaching from stale data. */
      s_velocity_last_feedback = feedback;
      s_velocity_last_time_ms = now_ms;
    }
  }
  s_velocity_input_was_valid = input_valid ? 1U : 0U;
  if (velocity_q4 > 32767)
  {
    velocity_q4 = 32767;
  }
  else if (velocity_q4 < -32768)
  {
    velocity_q4 = -32768;
  }
  Servo_Adaptive_Update(now_ms,
                       (int16_t)velocity_q4,
                       HBridge_GetDuty(),
                       input_valid && (s_startup_done != 0U) && velocity_valid);

  if (!input_valid)
  {
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
    LcdmProductionMotion_Reset(&s_lcdm_production_motion);
    s_lcdm_production_motion.last_command_us = input_us;
    s_lcdm_production_motion.command_seeded = 1U;
#endif
#if BOARD_TSSOP20_DEBUG_PINS
    s_breakaway_available = false;
    s_breakaway_command_us = 0U;
    s_breakaway_direction = 0;
#endif
    /* 失信号分支：按参数选择滑行、锁原位置，或回到 1500us 中位。 */
    if (!Servo_Params_FlagEnabled(SERVO_PARAM_FLAG_LOSE_PPM_LOCK))
    {
      HBridge_Coast();
      s_status.state = SERVO_STATE_NO_SIGNAL;
      s_status.target_adc = target;
      s_status.error_adc = 0;
      s_status.motor_duty = 0;
      s_hold_active = 0U;
      ServoStabilityTimer_Reset(&s_hold_settle_timer);
      return;
    }

    if (Servo_Params_FlagEnabled(SERVO_PARAM_FLAG_LOSE_PPM_ENABLE))
    {
      target = Servo_Control_MapPulseToAdc(params->pulse_center_us);
    }
    else
    {
      target = s_status.target_adc;
    }
  }

#if SERVO_R01_PRODUCTION_LOOP_TEST && !SERVO_R01_CENTER_RETURN_TEST
  if (g_r01_production_test_active != 0U)
  {
    if (s_r01_prod_anchor_seeded == 0U)
    {
#if SERVO_R01_TEST_FIXED_FEEDBACK_ORIGIN
      /* Paired internal trials must return to the same physical feedback
       * origin. Map the anchor pulse to the configured absolute ADC point;
       * do not silently redefine that point from the current position. */
      s_r01_prod_center_offset_adc = (int16_t)(
          (int32_t)SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC -
          (int32_t)Servo_Control_MapPulseToAdc(SERVO_R01_TEST_ANCHOR_PULSE_US));
      s_r01_prod_anchor_feedback_adc =
          SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC;
#else
      s_r01_prod_center_offset_adc = (int16_t)((int32_t)feedback -
          (int32_t)Servo_Control_MapPulseToAdc(SERVO_R01_TEST_ANCHOR_PULSE_US));
      s_r01_prod_anchor_feedback_adc = feedback;
#endif
      s_r01_prod_anchor_raw_adc = R01RawAnchor_Get();
      s_r01_prod_raw_guard_last_sample_ms = ADC_Feedback_GetRawSampleMs();
      s_r01_prod_raw_guard_samples = 0U;
      s_r01_prod_guard_brake_reason = 0U;
      g_r01_prod_anchor_adc = s_r01_prod_anchor_feedback_adc;
      g_r01_prod_anchor_raw_adc = s_r01_prod_anchor_raw_adc;
      g_r01_prod_center_offset_adc = s_r01_prod_center_offset_adc;
      s_r01_prod_anchor_seeded = 1U;
      g_r01_prod_motion_locked = 0U;
      g_r01_prod_motion_lock_reason = 0U;
      s_r01_prod_lock_telemetry_captured = 0U;
      g_r01_prod_max_displacement_adc = 0U;
      g_r01_prod_signed_displacement_adc = 0;
      g_r01_prod_max_raw_displacement_adc = 0U;
      g_r01_prod_raw_displacement_adc = 0;
    }
    int32_t displacement = (int32_t)feedback - (int32_t)s_r01_prod_anchor_feedback_adc;
    int32_t guard_displacement = (SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC != 0U) ?
        ((int32_t)feedback - (int32_t)SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC) :
        displacement;
    int32_t raw_displacement = (int32_t)ADC_Feedback_GetRaw() -
                               (int32_t)s_r01_prod_anchor_raw_adc;
    int32_t raw_guard_displacement =
        (SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC != 0U) ?
        ((int32_t)ADC_Feedback_GetRaw() -
         (int32_t)SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC) : raw_displacement;
    g_r01_prod_signed_displacement_adc = (int16_t)displacement;
    g_r01_prod_raw_displacement_adc = (int16_t)raw_displacement;
    if (displacement < 0) displacement = -displacement;
    int32_t abs_guard_displacement = guard_displacement;
    if (abs_guard_displacement < 0) abs_guard_displacement = -abs_guard_displacement;
    int32_t raw_abs_displacement = raw_displacement;
    if (raw_abs_displacement < 0) raw_abs_displacement = -raw_abs_displacement;
    int32_t raw_abs_guard_displacement = raw_guard_displacement;
    if (raw_abs_guard_displacement < 0)
      raw_abs_guard_displacement = -raw_abs_guard_displacement;
    if (abs_guard_displacement > g_r01_prod_max_displacement_adc)
      g_r01_prod_max_displacement_adc = (uint16_t)abs_guard_displacement;
    if (raw_abs_guard_displacement > g_r01_prod_max_raw_displacement_adc)
      g_r01_prod_max_raw_displacement_adc = (uint16_t)raw_abs_guard_displacement;
    uint8_t guard_reason = 0U;
    if ((uint32_t)abs_guard_displacement >= SERVO_R01_TEST_POSITION_LIMIT_ADC)
      guard_reason |= 1U;
    uint32_t raw_sample_ms = ADC_Feedback_GetRawSampleMs();
    if (raw_sample_ms != s_r01_prod_raw_guard_last_sample_ms)
    {
      s_r01_prod_raw_guard_last_sample_ms = raw_sample_ms;
      uint32_t raw_guard_threshold =
          (SERVO_R01_TEST_POSITION_LIMIT_ADC >
           SERVO_R01_TEST_RAW_GUARD_FILTER_MARGIN_ADC) ?
          (SERVO_R01_TEST_POSITION_LIMIT_ADC -
           SERVO_R01_TEST_RAW_GUARD_FILTER_MARGIN_ADC) :
          SERVO_R01_TEST_POSITION_LIMIT_ADC;
      if ((uint32_t)raw_abs_guard_displacement >= raw_guard_threshold)
      {
        if (s_r01_prod_raw_guard_samples < 2U)
          s_r01_prod_raw_guard_samples++;
      }
      else
      {
        s_r01_prod_raw_guard_samples = 0U;
      }
    }
    if (s_r01_prod_raw_guard_samples >= 2U)
    {
      /* Two distinct raw conversions beyond an inner guard are sufficient.
       * Do not also wait for the IIR feedback to catch up: the filtered value
       * can lag enough to hide real post-drive coast beyond the test window. */
      guard_reason |= 2U;
    }
    if (guard_reason != 0U && s_r01_micro_phase == 1U &&
        R01BreakawayPulse_ShouldCoastOnRawGuard(
            guard_reason, s_r01_micro_motion_seen != 0U))
    {
      /* Raw-only protection without filtered motion confirmation is not a
       * reliable velocity estimate. Coast and latch instead of reversing. */
      g_r01_prod_motion_locked = 1U;
      g_r01_prod_motion_lock_reason |= guard_reason;
      s_r01_micro_phase = 0U;
      s_r01_micro_direction = 0;
      g_r01_production_test_active = 0U;
      g_r01_active_test_arm_request = 2U;
      HBridge_Coast();
    }
    else if (guard_reason != 0U && s_r01_micro_phase == 1U)
    {
      /* At the displacement guard, stop the forward push and complete a
       * bounded counter-drive brake before latching coast. Cutting PWM here
       * made the mechanism coast past the target in P41/P42. */
      s_r01_prod_guard_brake_reason |= guard_reason;
      s_r01_micro_phase = 2U;
      s_r01_micro_brake_start_ms = now_ms;
      s_r01_micro_motion_samples = 0U;
      g_r01_prod_fine_exit = 1U;
    }
    else if (guard_reason != 0U && s_r01_micro_phase == 2U)
    {
      s_r01_prod_guard_brake_reason |= guard_reason;
    }
    else if (guard_reason != 0U)
    {
      g_r01_prod_motion_locked = 1U;
      g_r01_prod_motion_lock_reason |= guard_reason;
    }
    if (s_r01_prod_guard_brake_reason != 0U &&
        (s_r01_micro_phase != 2U ||
         (uint32_t)(now_ms - s_r01_micro_brake_start_ms) >= 16U))
    {
      g_r01_prod_motion_locked = 1U;
      g_r01_prod_motion_lock_reason |= s_r01_prod_guard_brake_reason;
      s_r01_prod_guard_brake_reason = 0U;
    }
    int32_t anchored_target = (int32_t)target + s_r01_prod_center_offset_adc;
    if (anchored_target < 0) anchored_target = 0;
    if (anchored_target > 4095) anchored_target = 4095;
    target = (uint16_t)anchored_target;
    if (g_r01_prod_motion_locked != 0U)
    {
      if (s_r01_prod_lock_telemetry_captured == 0U)
      {
        g_r01_prod_lock_time_ms = HAL_GetTick();
        g_r01_prod_lock_input_us = input_us;
        g_r01_prod_lock_feedback_adc = feedback;
        g_r01_prod_lock_raw_adc = ADC_Feedback_GetRaw();
        g_r01_prod_lock_target_adc = target;
        g_r01_prod_lock_error_adc = (int16_t)((int32_t)target - feedback);
        g_r01_prod_lock_bridge_duty = HBridge_GetDuty();
        s_r01_prod_lock_telemetry_captured = 1U;
      }
      HBridge_Coast();
      s_status.state = SERVO_STATE_HOLD;
      s_status.target_adc = target;
      s_status.error_adc = (int16_t)((int32_t)target - feedback);
      s_status.motor_duty = 0;
      return;
    }
  }
#endif

  if (Servo_Params_FlagEnabled(SERVO_PARAM_FLAG_SOFT_START))
  {
    /* 软启动不是限制马达 PWM，而是限制“目标位置”的移动速度。 */
    uint16_t step = params->soft_start_step_count;
    if ((s_startup_ramping != 0U) && (params->startup_step_count > 0U))
    {
      step = params->startup_step_count;
    }
    if (step == 0U)
    {
      step = 1U;
    }
    if (target > (uint16_t)(s_ramped_target + step))
    {
      s_ramped_target = (uint16_t)(s_ramped_target + step);
    }
    else if ((uint16_t)(target + step) < s_ramped_target)
    {
      s_ramped_target = (uint16_t)(s_ramped_target - step);
    }
    else
    {
      s_ramped_target = target;
      s_startup_ramping = 0U;
    }
    effective_target = s_ramped_target;
  }
  else
  {
    effective_target = target;
    s_ramped_target = target;
  }

  error = (int16_t)((int32_t)effective_target - (int32_t)feedback);
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
  {
    bool brake_reverse = (velocity_q4 < 0);
    int16_t phase_velocity_q4 = (int16_t)velocity_q4;
    bool raw_velocity_selected = false;
    (void)LcdmRawVelocityGuard_Update(
        &s_lcdm_raw_velocity_guard, now_ms,
        ADC_Feedback_GetRawSampleMs(), ADC_Feedback_GetRaw(),
        (int16_t)velocity_q4, input_valid && velocity_valid,
        &phase_velocity_q4, &raw_velocity_selected);
    (void)raw_velocity_selected;
    brake_reverse = (phase_velocity_q4 < 0);
    uint16_t brake_accel_q8 = brake_reverse ?
        g_servo_adaptive_brake_accel_q8_reverse :
        g_servo_adaptive_brake_accel_q8_forward;
    uint16_t brake_samples = brake_reverse ?
        g_servo_adaptive_brake_samples_reverse :
        g_servo_adaptive_brake_samples_forward;
    int32_t phase_error_q4 = (int32_t)error * 16;
    production_motion_output = LcdmProductionMotion_Update(
        &s_lcdm_production_motion, now_ms, input_us, input_valid,
        velocity_valid, phase_error_q4, phase_velocity_q4, control_max_duty,
        brake_accel_q8, brake_samples);
    if (production_motion_output.phase == LCDM_MOTION_PHASE_TIMEOUT)
    {
      /* A phase timeout invalidates the velocity interval and learner seed.
       * Do not let the first post-fault sample bridge across the fault. */
      Servo_Adaptive_Update(now_ms, 0, 0, false);
      s_velocity_seeded = 0U;
      s_velocity_input_was_valid = 0U;
      HBridge_Coast();
      s_status.state = SERVO_STATE_STALL_PROTECT;
      s_status.target_adc = feedback;
      s_status.error_adc = 0;
      s_status.motor_duty = 0;
      s_stall_ms = 0U;
      s_hold_active = 0U;
      ServoStabilityTimer_Reset(&s_hold_settle_timer);
      return;
    }
  }
#endif
  if (s_hold_settle_target_adc != effective_target)
  {
    s_hold_settle_target_adc = effective_target;
    ServoStabilityTimer_Reset(&s_hold_settle_timer);
  }
  s_status.target_adc = effective_target;
  s_status.error_adc = error;
  uint16_t abs_error = abs_i16(error);
#if SERVO_R01_PRODUCTION_LOOP_TEST && BOARD_TSSOP20_DEBUG_PINS && \
    (!SERVO_R01_TEST_STAIRCASE || SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS > 0)
  /* Internal bench candidate: the input reference qualifies motion; the
   * position target continues to come from the complete absolute command. */
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && \
    SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U && \
    SERVO_R01_TEST_PRELOAD_STEP_US != 0
  if ((g_r01_test_preload_motion_confirmed != 0U) &&
      (g_r01_test_preload_micro_ready == 0U))
  {
    /* Freeze the one-shot at the first confirmed same-direction take-up.
     * After a short coast, the independent microstep starts from this point. */
    HBridge_Coast();
    s_status.state = SERVO_STATE_HOLD;
    s_status.motor_duty = 0;
    s_last_feedback = feedback;
    return;
  }
  int32_t preload_pulse = (int32_t)SERVO_R01_TEST_ANCHOR_PULSE_US +
                          (int32_t)SERVO_R01_TEST_PRELOAD_STEP_US;
  bool diagnostic_preload_reference =
      (g_r01_production_test_active != 0U) &&
      ((int32_t)input_us == preload_pulse);
  if (diagnostic_preload_reference)
  {
    if (s_r01_diag_preload_active == 0U)
    {
      s_r01_diag_preload_active = 1U;
      /* Capture the same-direction take-up start once. Keep absolute-position
       * protection independent so preload cannot walk its guard forward. */
      s_r01_micro_reference_us = input_us;
      s_r01_micro_direction = 0;
      s_r01_micro_request_dir = 0;
      s_r01_micro_phase = 0U;
      s_r01_prod_anchor_feedback_adc = feedback;
      s_r01_prod_anchor_raw_adc = R01RawAnchor_Get();
      g_r01_prod_anchor_adc = feedback;
      g_r01_prod_anchor_raw_adc = s_r01_prod_anchor_raw_adc;
      g_r01_prod_max_displacement_adc = 0U;
      g_r01_prod_max_raw_displacement_adc = 0U;
    }
  }
  else
#endif
  if (!input_valid || s_r01_micro_reference_us == 0U)
  {
    s_r01_micro_reference_us = input_us;
    s_r01_micro_direction = 0;
    s_r01_micro_request_dir = 0;
    s_r01_micro_phase = 0U;
  }
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
  /* The explicitly selected R01 sensitivity diagnostic must observe each
   * one-microsecond command, whether supplied by its internal simulator or
   * by the later external-input confirmation run. */
  else if (abs_i16((int16_t)((int32_t)input_us - s_r01_micro_reference_us)) >= 1U)
#else
  else if (abs_i16((int16_t)((int32_t)input_us - s_r01_micro_reference_us)) >= 3U)
#endif
  {
    uint16_t reference = s_r01_micro_reference_us;
    uint16_t delta_us = abs_i16((int16_t)((int32_t)input_us - reference));
    int32_t delta_adc = (int32_t)Servo_Control_MapPulseToAdc(input_us) -
                        Servo_Control_MapPulseToAdc(reference);
    if (delta_us >= 8U || delta_adc * s_r01_micro_direction < 0)
    {
      s_r01_micro_reference_us = input_us;
      s_r01_micro_direction = 0;
      s_r01_micro_phase = 0U;
    }
    else
    {
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
      /* Hold the reference while one bounded response is in flight. The
       * command is consumed when the pulse/coast/brake window completes. */
      if (s_r01_micro_phase == 0U)
        s_r01_micro_reference_us = input_us;
#else
      s_r01_micro_reference_us = input_us;
#endif
    }
    s_r01_micro_request_dir = 0;
    if (delta_us < 8U && delta_adc != 0 && s_r01_micro_direction == 0)
    {
      s_r01_micro_request_dir = (delta_adc > 0) ? 1 : -1;
      s_r01_micro_request_ms = now_ms;
    }
  }

  if (s_r01_micro_request_dir != 0)
  {
    /* A single noisy feedback sample must not discard a qualified command. */
    if (now_ms - s_r01_micro_request_ms >= 12U)
    {
      s_r01_micro_request_dir = 0;
      g_r01_prod_fine_exit = 4U;
    }
    else if (effective_target == target &&
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
             (int32_t)error * s_r01_micro_request_dir >= 1)
#else
             (int32_t)error * s_r01_micro_request_dir >= 2)
#endif
    {
      s_r01_micro_start_feedback = feedback;
      s_r01_micro_start_raw = R01RawAnchor_Get();
      s_r01_micro_start_ms = now_ms;
      s_r01_micro_last_feedback_sample_ms = ADC_Feedback_GetRawSampleMs();
      s_r01_micro_direction = s_r01_micro_request_dir;
      s_r01_micro_request_dir = 0;
      s_r01_micro_motion_samples = 0U;
      s_r01_micro_motion_seen = 0U;
      g_r01_prod_micro_motion_samples = 0U;
      g_r01_prod_micro_motion_seen = 0U;
      s_r01_micro_motion_seen_ms = 0U;
      s_r01_micro_arrival_samples = 0U;
      R01RawPrebrakeVote_Reset(&s_r01_micro_prebrake_vote);
      R01RawMotionVote_Reset(&s_r01_micro_raw_motion_vote);
      s_r01_micro_phase = 1U;
    }
  }

  bool micro_brake_drive = false;
  bool micro_brake_coast = false;
  uint16_t micro_reverse_pause_ms = params->reverse_pause_ms;
#if SERVO_R01_PRODUCTION_LOOP_TEST && BOARD_TSSOP20_DEBUG_PINS
  /* Keep the production reversal pause unchanged. Only the explicitly armed
   * diagnostic uses its separately selected counter-drive transition. */
  micro_reverse_pause_ms = SERVO_R01_TEST_REVERSE_PAUSE_MS;
#endif
  if (s_r01_micro_phase == 1U)
  {
    uint32_t drive_elapsed_ms = now_ms - s_r01_micro_start_ms;
    bool prebrake = false;
    uint32_t feedback_sample_ms = ADC_Feedback_GetRawSampleMs();
    if (feedback_sample_ms != s_r01_micro_last_feedback_sample_ms)
    {
      s_r01_micro_last_feedback_sample_ms = feedback_sample_ms;
      int32_t feedback_travel = ((int32_t)feedback -
                                 s_r01_micro_start_feedback) *
                                s_r01_micro_direction;
      uint16_t raw_feedback = ADC_Feedback_GetRaw();
      bool raw_motion_confirmed = R01RawMotionVote_Update(
          &s_r01_micro_raw_motion_vote, s_r01_micro_direction,
          raw_feedback, s_r01_micro_start_raw);
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
      /* Sensitivity acceptance starts only after a measurable same-direction
       * movement. A 1..2 ADC change is within the observed static noise and
       * must not authorize reverse counter-drive. Require three distinct
       * filtered samples, each at least 3 counts beyond the microstep anchor. */
      (void)raw_motion_confirmed;
      s_r01_micro_motion_samples =
          (feedback_travel >= 3) ?
          (uint8_t)(s_r01_micro_motion_samples + 1U) : 0U;
      g_r01_prod_micro_motion_samples = s_r01_micro_motion_samples;
      if ((s_r01_micro_motion_samples >= 3U) &&
#else
      s_r01_micro_motion_samples = (feedback_travel >= 2) ?
          (uint8_t)(s_r01_micro_motion_samples + 1U) : 0U;
      if (((s_r01_micro_motion_samples >= 2U) || raw_motion_confirmed) &&
#endif
          (s_r01_micro_motion_seen == 0U))
      {
        s_r01_micro_motion_seen = 1U;
        g_r01_prod_micro_motion_seen = 1U;
        s_r01_micro_motion_seen_ms = now_ms;
      }
      /* A 2-of-3 directional raw-motion vote can confirm motion sooner than
       * the IIR filter, but raw proximity still needs persistent feedback and
       * the same target-distance guard before counter-drive. */
      bool motion_confirmed = s_r01_micro_motion_seen != 0U;
      bool raw_prebrake_sample = motion_confirmed &&
          R01RawPrebrakeVote_QualifiesSample(
          s_r01_micro_direction, raw_feedback, s_r01_micro_start_raw,
          target, drive_elapsed_ms);
      bool rapid_prebrake = motion_confirmed &&
          R01RawPrebrakeVote_IsRapidSample(
          s_r01_micro_direction, raw_feedback, s_r01_micro_start_raw,
          target, drive_elapsed_ms);
      bool voted_prebrake = R01RawPrebrakeVote_Update(
          &s_r01_micro_prebrake_vote, raw_prebrake_sample);
      prebrake = R01RawPrebrakeVote_ShouldBrake(
          motion_confirmed, voted_prebrake, rapid_prebrake);
      if (raw_motion_confirmed && raw_prebrake_sample)
      {
        prebrake = true;
      }
      if ((int32_t)error * s_r01_micro_direction <= 1)
      {
        if (s_r01_micro_arrival_samples < 2U)
          s_r01_micro_arrival_samples++;
      }
      else
      {
        s_r01_micro_arrival_samples = 0U;
      }
    }
    bool arrival = (s_r01_micro_arrival_samples >= 2U);
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
    /* Direct sensitivity characterization uses a bounded, configurable
     * window so the guarded test can accumulate startup energy without
     * increasing peak duty. */
    bool expired = drive_elapsed_ms >= SERVO_R01_TEST_DIRECT_MICRO_WINDOW_MS;
#elif SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS > 0
    bool expired = drive_elapsed_ms >= SERVO_R01_TEST_STAIRCASE_MICRO_WINDOW_MS;
#else
    bool expired = drive_elapsed_ms >= 45U;
#endif
    if (arrival || prebrake)
    {
      g_r01_prod_fine_exit = arrival ? 1U : 5U;
      s_r01_micro_phase = 2U;
      s_r01_micro_brake_start_ms = now_ms;
    }
    else if (expired)
    {
      g_r01_prod_fine_exit = 2U;
      if (R01BreakawayPulse_ShouldAbortWithoutMotion(
              true, s_r01_micro_motion_seen != 0U))
      {
        /* Do not blindly counter-drive when ADC has never confirmed motion:
         * B16 timed out then reversed, producing a negative final displacement.
         * Return now so normal PID duty cannot restart in this same update. */
        s_r01_micro_phase = 0U;
        s_r01_micro_direction = 0;
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
        /* A no-motion 1-us trial is not the end of the same-direction
         * sensitivity check. Coast this bounded pulse and consume it so a
         * subsequent +1-us input can continue through +2/+3 us. */
        s_r01_micro_reference_us = input_us;
#elif SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_TEST_STAIRCASE
        /* In the cumulative-input bench run, a single 3-us breakaway pulse
         * timing out is not failure of the whole accumulated command. Coast
         * this pulse and let the commanded staircase continue; the global
         * displacement and timeout guards still terminate the run. */
#else
        g_r01_production_test_active = 0U;
        g_r01_active_test_arm_request = 2U;
#endif
        HBridge_Coast();
        s_status.state = SERVO_STATE_HOLD;
        s_status.target_adc = target;
        s_status.error_adc = error;
        s_status.motor_duty = 0;
        s_status.input_valid = input_valid;
        return;
      }
      else
      {
        s_r01_micro_phase = 2U;
        s_r01_micro_brake_start_ms = now_ms;
      }
    }
  }
  if (s_r01_micro_phase == 2U)
  {
    uint32_t brake_elapsed_ms = now_ms - s_r01_micro_brake_start_ms;
    int32_t target_distance = (int32_t)target - s_r01_micro_start_feedback;
    if (target_distance < 0) target_distance = -target_distance;
    uint16_t micro_counterdrive_ms =
        R01BreakawayPulse_GetCounterDriveMsForDirection(
            (uint16_t)target_distance, s_r01_micro_direction);
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_TEST_MICRO_COUNTERDRIVE_MS > 0U
    micro_counterdrive_ms = SERVO_R01_TEST_MICRO_COUNTERDRIVE_MS;
#endif
    uint32_t brake_window_ms = (uint32_t)micro_reverse_pause_ms +
                               micro_counterdrive_ms + 4U;
    if (brake_elapsed_ms >= brake_window_ms)
    {
      s_r01_micro_phase = 0U;
      s_r01_micro_direction = 0;
#if SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY
      s_r01_micro_reference_us = input_us;
      /* Keep the bounded sensitivity diagnostic armed for the next distinct
       * 1..3 us command. Global position and time guards remain. */
#else
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_TEST_STAIRCASE
      /* A completed 3-us production microstep is one segment of the armed
       * cumulative staircase. Coast between segments, but keep the overall
       * staircase armed until its own return/timeout/position guard. */
#else
      /* A bench micro-step is one bounded action. Do not fall through to the
       * normal PID and silently re-energize after its coast/brake window. */
      g_r01_production_test_active = 0U;
      g_r01_active_test_arm_request = 2U;
#endif
#endif
      HBridge_Coast();
      s_status.state = SERVO_STATE_HOLD;
      s_status.target_adc = target;
      s_status.error_adc = error;
      s_status.motor_duty = 0;
      s_status.input_valid = input_valid;
      return;
    }
    else if (R01BreakawayPulse_IsCounterDriveOn(
                 brake_elapsed_ms, micro_reverse_pause_ms,
                 micro_counterdrive_ms))
    {
      micro_brake_drive = true;
    }
    else
    {
      micro_brake_coast = true;
    }
  }
  bool micro_drive = (s_r01_micro_phase != 0U);
#else
  bool micro_brake_drive = false;
  bool micro_brake_coast = false;
  uint16_t micro_reverse_pause_ms = params->reverse_pause_ms;
  const bool micro_drive = false;
#endif

#if BOARD_TSSOP20_DEBUG_PINS
  bool fine_boost_requested = false;
  if (s_breakaway_fine && s_breakaway_direction != 0 &&
      (abs_error <= deadband_count || (int32_t)error * s_breakaway_direction <= 0))
  {
    s_breakaway_available = false;
    s_breakaway_direction = 0;
#if SERVO_R01_PRODUCTION_LOOP_TEST
    g_r01_prod_fine_exit = 3U; /* arrival or target crossed */
#endif
  }
#endif
#if BOARD_TSSOP20_DEBUG_PINS
  if (s_precoast_target_adc != target || !input_valid)
  {
    s_precoast_target_adc = target;
    s_precoast_origin_adc = feedback;
    s_precoast_velocity_adc = feedback;
    s_precoast_velocity_ms = now_ms;
    s_precoast_velocity_q4 = 0;
    s_precoast_until_ms = 0U;
    s_precoast_used = false;
    if (!input_valid || !s_r01_test_active_brake_on)
    {
      s_r01_test_active_brake_used = false;
      s_r01_test_active_brake_on = false;
      s_r01_test_active_brake_motion_dir = 0;
      s_r01_test_active_brake_slow_samples = 0U;
      s_r01_test_active_brake_last_sample_ms = ADC_Feedback_GetRawSampleMs();
    }
  }
  uint32_t coast_sample_ms = now_ms - s_precoast_velocity_ms;
  if (coast_sample_ms >= 6U)
  {
    s_precoast_velocity_q4 = (coast_sample_ms <= 12U) ?
        (int16_t)(((int32_t)feedback - s_precoast_velocity_adc) * 16 /
                  (int32_t)coast_sample_ms) : 0;
    s_precoast_velocity_adc = feedback;
    s_precoast_velocity_ms = now_ms;
  }

  int32_t velocity_along_q4 = error > 0 ? s_precoast_velocity_q4 :
                                           -(int32_t)s_precoast_velocity_q4;
  /* Bench data show that longer travel toward lower ADC needs more room
   * to coast than short moves on this TSSOP20 mechanism. */
  bool longer_move = abs_i16((int16_t)((int32_t)s_precoast_origin_adc - target)) >= 48U;
  bool longer_reverse = longer_move && target < s_precoast_origin_adc;
  uint32_t coast_prediction_ms = longer_reverse ? 16U : 10U;
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    SERVO_R01_TEST_ACTIVE_BRAKE_LEAD_ADC > 0U && \
    SERVO_R01_TEST_ACTIVE_BRAKE_DUTY > 0U && BOARD_TSSOP20_DEBUG_PINS
  bool diagnostic_brake_owns_approach =
      (g_r01_production_test_active != 0U);
#else
  bool diagnostic_brake_owns_approach = false;
#endif
  /* In the armed active-brake experiment, let the velocity-gated counter-drive
   * own the endpoint approach. The generic coast predictor is evaluated only
   * when that experiment is inactive; otherwise it can short-circuit the
   * controller before the measured-speed brake is applied. */
  if (!diagnostic_brake_owns_approach && input_valid &&
      effective_target == target && !s_precoast_used &&
      abs_error > deadband_count && velocity_along_q4 >= 8 &&
      abs_error <= (uint32_t)deadband_count + (longer_move ? 5U : 0U) +
                   ((uint32_t)velocity_along_q4 * coast_prediction_ms + 15U) / 16U)
  {
    s_precoast_used = true;
#if SERVO_R01_PRODUCTION_LOOP_TEST
    g_r01_prod_precoast_adc = feedback;
    g_r01_prod_precoast_velocity_q4 = s_precoast_velocity_q4;
#endif
    s_precoast_until_ms = now_ms + (longer_reverse ? 18U : 12U);
  }
  if (s_precoast_until_ms != 0U && time_before(now_ms, s_precoast_until_ms)
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
      && !production_motion_output.active
#endif
      )
  {
    HBridge_Coast();
    s_status.state = SERVO_STATE_DRIVE;
    s_status.motor_duty = 0;
    s_hold_active = 0U;
    s_last_feedback = feedback;
    return;
  }
  s_precoast_until_ms = 0U;
#endif
#if SERVO_R01_PRODUCTION_LOOP_TEST
  /* The guarded R01 diagnostic deliberately parks at its anchor before the
   * command step.  The production boost_duty is a minimum drive once the
   * normal closed loop is active, so without this diagnostic-only deadband
   * gate it applies PWM even at the anchor (error near zero).  That unwanted
   * anchor drive obscures the requested direction test and can trip the raw
   * ADC displacement guard before the pulse step begins. */
  if ((g_r01_production_test_active != 0U) && (abs_error <= deadband_count) && !micro_drive)
  {
    HBridge_Coast();
    s_status.state = SERVO_STATE_HOLD;
    s_status.motor_duty = 0;
    s_stall_ms = 0U;
    s_last_feedback = feedback;
    return;
  }
#endif
  hold_limit = (s_hold_active != 0U) ? params->hold_exit_band_count : deadband_count;
  if (hold_limit < deadband_count)
  {
    hold_limit = deadband_count;
  }
#if SERVO_R01_PRODUCTION_LOOP_TEST
  if (g_r01_production_test_active != 0U)
  {
    hold_limit = deadband_count;
  }
#endif

  bool velocity_settled = velocity_valid &&
                          (abs_i16((int16_t)velocity_q4) <=
                           SERVO_HOLD_SETTLE_MAX_VELOCITY_Q4);
  bool hold_candidate = (abs_error <= hold_limit) && velocity_settled;
  uint32_t stable_dt_ms = (hold_dt_ms <= SERVO_HOLD_SETTLE_MAX_SAMPLE_GAP_MS) ?
                          hold_dt_ms : (SERVO_HOLD_SETTLE_MAX_SAMPLE_GAP_MS + 1U);
  bool hold_confirmed = ServoStabilityTimer_Update(&s_hold_settle_timer,
                                                    hold_candidate,
                                                    stable_dt_ms,
                                                    params->hold_settle_ms,
                                                    SERVO_HOLD_SETTLE_MAX_SAMPLE_GAP_MS);

  if (hold_confirmed && !micro_drive
#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
      && !production_motion_output.active
#endif
      )
  {
    /* 进入到位区后按参数选择滑行、持续刹车或短刹车后滑行。 */
    if (s_hold_active == 0U)
    {
      s_hold_active = 1U;
      s_hold_enter_ms = now_ms;
    }
    apply_hold_output(params, now_ms);
    s_status.state = SERVO_STATE_HOLD;
    s_status.motor_duty = 0;
    s_stall_ms = 0U;
    s_last_feedback = feedback;
    return;
  }
  s_hold_active = 0U;

  if (Servo_Params_FlagEnabled(SERVO_PARAM_FLAG_OL_PROTECT) &&
      time_before(now_ms, s_recover_until_ms))
  {
    /* 堵转保护恢复等待期内不再驱动，防止反复冲击齿轮和马达。 */
    HBridge_Coast();
    s_status.state = SERVO_STATE_STALL_PROTECT;
    s_status.motor_duty = 0;
    return;
  }

  uint16_t gain_q8 = params->stretcher_q8;
  uint16_t boost_duty = params->boost_duty;
  if (abs_error <= params->close_error_count)
  {
    gain_q8 = params->close_stretcher_q8;
    boost_duty = params->close_boost_duty;
  }
  else if (abs_error <= params->approach_error_count)
  {
    gain_q8 = params->approach_stretcher_q8;
    boost_duty = params->approach_boost_duty;
  }
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    BOARD_TSSOP20_DEBUG_PINS
  /* A 1-count stop band makes the real close-loop boost visible. If it is
   * below the measured breakaway range, the actuator stalls outside target. */
  if (abs_error <= params->close_error_count &&
      SERVO_R01_TEST_CLOSE_BOOST_DUTY > 0U)
  {
    boost_duty = SERVO_R01_TEST_CLOSE_BOOST_DUTY;
  }
#endif
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    SERVO_R01_TEST_PRELOAD_FORCE_RAMP && SERVO_R01_TEST_DIRECT_MICRO_SENSITIVITY && \
    SERVO_R01_TEST_PRELOAD_HOLD_MS > 0U && BOARD_TSSOP20_DEBUG_PINS
  if ((preload_force_duty > 0U) && (abs_error > deadband_count))
  {
    boost_duty = preload_force_duty;
  }
#endif

  /* 近目标、中距离、大误差分段增益，避免到位附近嗞嗞声和反复抖动。 */
  int32_t calc = (((int32_t)abs_error * (int32_t)gain_q8) >> 8);
  calc += boost_duty;
  duty = clamp_i16(calc, boost_duty, control_max_duty);
  if (error < 0)
  {
    duty = (int16_t)-duty;
  }

  if (duty > 0)
  {
    /* Speed Adj 分开修正正反转速度，补偿机构左右阻力差。 */
    duty = clamp_i16(((int32_t)duty * params->forward_speed_q8) >> 8, 0, control_max_duty);
  }
  else if (duty < 0)
  {
    duty = (int16_t)-clamp_i16((((int32_t)(-duty)) * params->reverse_speed_q8) >> 8,
                               0,
                               control_max_duty);
  }

#if BOARD_TSSOP20_DEBUG_PINS
  /* Give a new command one bounded chance to overcome static friction.
   * Use the un-ramped input command to avoid rearming on every ramp tick. */
  if (input_valid && (s_breakaway_command_us == 0U ||
      abs_i16((int16_t)((int32_t)input_us - s_breakaway_command_us)) >= 8U))
  {
    s_breakaway_command_us = input_us;
    s_breakaway_origin_adc = feedback;
    s_breakaway_start_ms = now_ms;
    s_breakaway_available = true;
    s_breakaway_fine = abs_i16((int16_t)((int32_t)target - feedback)) < 24U;
    s_breakaway_direction = 0;
    s_breakaway_motion_samples = 0U;
  }
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_TEST_STAIRCASE
  /* The command cache also acts as a one-shot latch: clear the previous
   * fine-kick state only once when the final cumulative plateau is reached. */
  if (g_r01_production_test_active != 0U &&
      g_r01_test_sweep_result == 1U &&
      g_r01_test_sweep_stage >= SERVO_R01_TEST_STAIRCASE_RANGE_US &&
      s_breakaway_command_us != input_us)
  {
    s_breakaway_command_us = input_us;
    s_breakaway_fine = false;
  }
#endif
  if (s_breakaway_available && s_breakaway_fine)
  {
    int8_t direction = (error > 0) ? 1 : -1;
    if (s_breakaway_direction != 0)
    {
      int32_t travel = ((int32_t)feedback - s_breakaway_origin_adc) * s_breakaway_direction;
      s_breakaway_motion_samples = (travel >= 3) ?
          (uint8_t)(s_breakaway_motion_samples + 1U) : 0U;
    }
    uint8_t end_reason = 0U;
    if (s_breakaway_motion_samples >= 2U)
      end_reason = 1U;
    else if (!input_valid || now_ms - s_breakaway_start_ms >= 55U)
      end_reason = 2U;
    if (end_reason != 0U)
    {
      s_breakaway_available = false;
      s_breakaway_direction = 0;
#if SERVO_R01_PRODUCTION_LOOP_TEST
      g_r01_prod_fine_exit = end_reason;
#endif
    }
    else if (duty != 0 &&
        (s_breakaway_direction != 0 ||
         (velocity_valid && abs_i16((int16_t)velocity_q4) <= 8U &&
          abs_error >= (uint32_t)deadband_count + 4U)))
    {
      const uint16_t floor = control_max_duty < 220U ? control_max_duty : 220U;
      s_breakaway_direction = direction;
      if (abs_i16(duty) < floor)
      {
        duty = (int16_t)(floor * direction);
        fine_boost_requested = true;
      }
    }
  }
  else if (s_breakaway_available)
  {
    if (!input_valid || now_ms - s_breakaway_start_ms >= 65U ||
        abs_i16((int16_t)((int32_t)feedback - s_breakaway_origin_adc)) >= 4U)
    {
      s_breakaway_available = false;
    }
    else if (velocity_valid && abs_i16((int16_t)velocity_q4) <= 8U &&
             abs_error >= 24U && duty != 0)
    {
      const uint16_t floor = control_max_duty < 220U ? control_max_duty : 220U;
      if (abs_i16(duty) < floor)
        duty = duty > 0 ? (int16_t)floor : -(int16_t)floor;
    }
  }
#if SERVO_R01_PRODUCTION_LOOP_TEST && !SERVO_R01_CENTER_RETURN_TEST
  /* A direct test can start beyond the fine-friction region, so its initial
   * kick may expire before the target is near. Re-arm one fine kick on first
   * stable entry into that region. For a cumulative staircase, permit exactly
   * one such kick only after its final command plateau is reached; this avoids
   * repeating the endpoint kick on every 1-us staircase increment. */
  if (g_r01_production_test_active != 0U && input_valid &&
      !s_breakaway_available &&
      !s_breakaway_fine &&
      abs_error >= (uint32_t)deadband_count + 4U && abs_error <= 24U &&
      velocity_valid && abs_i16((int16_t)velocity_q4) <= 8U)
  {
    s_breakaway_available = true;
    s_breakaway_fine = true;
    s_breakaway_origin_adc = feedback;
    s_breakaway_start_ms = now_ms;
    s_breakaway_direction = 0;
    s_breakaway_motion_samples = 0U;
  }
#endif
#if !SERVO_R01_PRODUCTION_LOOP_TEST
  (void)fine_boost_requested;
#endif
#endif
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    BOARD_TSSOP20_DEBUG_PINS && SERVO_R01_TEST_CLOSE_BOOST_DUTY > 0U
  /* Near-target diagnostic uses the proven bounded kick/coast envelope.
   * Coast while feedback velocity is already carrying toward target; pulse
   * only when nearly stopped or moving away. Production control is untouched. */
  if (g_r01_production_test_active != 0U && input_valid &&
      abs_error > deadband_count && abs_error <= params->close_error_count)
  {
    if (!s_r01_close_pulse_active || s_r01_close_pulse_target_adc != target)
    {
      s_r01_close_pulse_active = true;
      s_r01_close_pulse_target_adc = target;
      s_r01_close_pulse_start_ms = now_ms;
    }
    int32_t velocity_toward_q4 = (error > 0) ? velocity_q4 : -velocity_q4;
    if (velocity_valid && velocity_toward_q4 > 8)
    {
      duty = 0;
      fine_boost_requested = false;
    }
    else
    {
      uint16_t pulse = R01BreakawayPulse_GetDuty(
          now_ms - s_r01_close_pulse_start_ms, false, 0U);
      uint16_t close_cap = SERVO_R01_TEST_CLOSE_BOOST_DUTY;
#if SERVO_R01_TEST_STAIRCASE && SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT && \
    SERVO_R01_TEST_STAIRCASE_RANGE_US <= 10U && \
    SERVO_R01_TEST_POSITION_LIMIT_ADC <= 50U && \
    SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC > 0U && SERVO_R01_TEST_TIMEOUT_MS <= 6000U
      if (!s_r01_short_kick_used && pulse != 0U && close_cap == 260U)
      {
        s_r01_short_kick_used = true;
        s_r01_short_kick_start_ms = now_ms;
      }
      if (s_r01_short_kick_used && close_cap == 260U &&
          (uint32_t)(now_ms - s_r01_short_kick_start_ms) < 2U)
        close_cap = 300U;
#endif
      if (pulse > close_cap)
        pulse = close_cap;
#if SERVO_R01_TEST_STAIRCASE && SERVO_R01_TEST_STAIRCASE_HOLD_ENDPOINT && \
    SERVO_R01_TEST_STAIRCASE_RANGE_US <= 10U && \
    SERVO_R01_TEST_POSITION_LIMIT_ADC <= 50U && \
    SERVO_R01_TEST_ABSOLUTE_ANCHOR_ADC > 0U && SERVO_R01_TEST_TIMEOUT_MS <= 6000U
      /* Observe delayed feedback after the one initial kick before allowing
       * another approach pulse. Active counterdrive below remains available. */
      if (s_r01_short_kick_used &&
          (uint32_t)(now_ms - s_r01_short_kick_start_ms) >= 2U &&
          (uint32_t)(now_ms - s_r01_short_kick_start_ms) < 60U)
        pulse = 0U;
      /* After the observation window, limit each correction to three control
       * ticks followed by 27 ms to observe its effect. The phase is anchored
       * to the one-shot, so 1-us target updates cannot restart a pulse. */
      if (s_r01_short_kick_used &&
          (uint32_t)(now_ms - s_r01_short_kick_start_ms) >= 60U)
        pulse = (((uint32_t)(now_ms - s_r01_short_kick_start_ms) - 60U) % 30U < 3U)
                    ? close_cap : 0U;
#endif
      if (pulse > SERVO_R01_TEST_MAX_DUTY)
        pulse = SERVO_R01_TEST_MAX_DUTY;
      duty = (int16_t)((error > 0) ? pulse : -(int16_t)pulse);
      fine_boost_requested = (pulse != 0U);
    }
  }
  else
  {
    s_r01_close_pulse_active = false;
    s_r01_close_pulse_target_adc = UINT16_MAX;
  }
#endif

#if SERVO_R01_PRODUCTION_LOOP_TEST && BOARD_TSSOP20_DEBUG_PINS
  if (micro_drive)
  {
    if (micro_brake_coast)
    {
      duty = 0;
    }
    else if (micro_brake_drive)
    {
      /* P44/P45 bracket negative braking at 260 permille. Positive braking
       * is raised to the 320-permille test cap after P48's small overshoot. */
      uint16_t brake_cap = (s_r01_micro_direction < 0) ? 260U : 320U;
      uint16_t brake = control_max_duty < brake_cap ? control_max_duty : brake_cap;
      duty = (int16_t)(brake * -s_r01_micro_direction);
    }
    else
    {
      uint16_t cap = control_max_duty < 220U ? control_max_duty : 220U;
      /* B8/B9 show that continuous breakaway energy can carry past a 3 us
       * target before the raw ADC reports movement. Use a short kick, coast,
       * and bounded approach pulses until movement is visible. */
      uint16_t pulse_cap = R01BreakawayPulse_GetDuty(
          (uint32_t)(now_ms - s_r01_micro_start_ms),
          s_r01_micro_motion_seen != 0U,
          (uint32_t)(now_ms - s_r01_micro_motion_seen_ms));
#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_TEST_MICRO_KICK_MS > 0U
      if (s_r01_micro_motion_seen == 0U &&
          (uint32_t)(now_ms - s_r01_micro_start_ms) <
              SERVO_R01_TEST_MICRO_KICK_MS)
      {
        /* Explicitly armed bench only: extend the bounded initial kick to
         * overcome static friction before returning to the burst/coast plan. */
        pulse_cap = 330U;
      }
#endif
      if (pulse_cap > cap)
      {
        cap = control_max_duty < pulse_cap ? control_max_duty : pulse_cap;
      }
      else
      {
        cap = pulse_cap;
      }
      duty = (int16_t)(cap * s_r01_micro_direction);
    }
    fine_boost_requested = (duty != 0);
  }
#endif

#if SERVO_R01_PRODUCTION_LOOP_TEST && SERVO_R01_EXPLICIT_ARM && \
    BOARD_TSSOP20_DEBUG_PINS && \
    SERVO_R01_TEST_ACTIVE_BRAKE_LEAD_ADC > 0U && \
    SERVO_R01_TEST_ACTIVE_BRAKE_DUTY > 0U
  bool r01_active_brake_window = true;
#if SERVO_R01_TEST_STAIRCASE
  /* Intermediate staircase targets move continuously in one direction.
   * Braking each intermediate point caused repeated direction changes. Wait
   * until the final target is latched, then use active braking to settle. */
  r01_active_brake_window =
      (g_r01_test_sweep_stage >=
       (SERVO_R01_TEST_STAIRCASE_RANGE_US / SERVO_R01_TEST_STEP_US));
#endif
  /* Latch the motion direction so crossing the final reference cannot turn
   * the counter-drive into acceleration in the original direction. */
  if (g_r01_production_test_active != 0U && input_valid &&
      r01_active_brake_window && abs_error > deadband_count &&
      !s_r01_test_active_brake_used)
  {
    int32_t velocity_toward_q4 = (error > 0) ? velocity_q4 : -velocity_q4;
    if (velocity_valid && velocity_toward_q4 > 4 &&
        abs_error <= SERVO_R01_TEST_ACTIVE_BRAKE_LEAD_ADC)
    {
      s_r01_test_active_brake_used = true;
      s_r01_test_active_brake_on = true;
      s_r01_test_active_brake_motion_dir = (error > 0) ? 1 : -1;
      s_r01_test_active_brake_slow_samples = 0U;
      s_r01_test_active_brake_last_sample_ms = ADC_Feedback_GetRawSampleMs();
    }
  }
  if (s_r01_test_active_brake_on)
  {
    int32_t velocity_toward_q4 = velocity_q4 * s_r01_test_active_brake_motion_dir;
    bool keep_counterdrive = true;
    if (velocity_valid && velocity_toward_q4 < -4)
    {
      /* Stop promptly if the brake has already reversed the measured motion. */
      keep_counterdrive = false;
    }
    else if (velocity_valid && velocity_toward_q4 <= 4)
    {
      /* Require three distinct fresh ADC sample intervals in the stop band.
       * One quantized zero-velocity estimate must not release the brake while
       * the mechanism is still coasting. */
      uint32_t raw_sample_ms = ADC_Feedback_GetRawSampleMs();
      if (raw_sample_ms != s_r01_test_active_brake_last_sample_ms)
      {
        s_r01_test_active_brake_last_sample_ms = raw_sample_ms;
        if (s_r01_test_active_brake_slow_samples < 3U)
          s_r01_test_active_brake_slow_samples++;
      }
      keep_counterdrive = (s_r01_test_active_brake_slow_samples < 3U);
    }

    if (keep_counterdrive)
    {
      uint16_t brake = SERVO_R01_TEST_ACTIVE_BRAKE_DUTY;
      if (brake > SERVO_R01_TEST_MAX_DUTY)
        brake = SERVO_R01_TEST_MAX_DUTY;
      duty = (int16_t)(-(int16_t)brake * s_r01_test_active_brake_motion_dir);
    }
    else
    {
      s_r01_test_active_brake_on = false;
      s_r01_test_active_brake_slow_samples = 0U;
      duty = 0;
    }
  }
#endif

#if SERVO_ENABLE_LCDM_PRODUCTION_PHASE
  if (production_motion_output.active)
  {
    /* Keep the feedback phase inside the existing direction pause, stall
     * detection, motor-reverse, and final H-bridge output path. */
    duty = production_motion_output.signed_duty_permille;
  }
#endif

  if (Servo_Params_FlagEnabled(SERVO_PARAM_FLAG_MOTOR_REVERSE))
  {
    duty = (int16_t)-duty;
  }

  int8_t new_dir = (duty > 0) ? 1 : ((duty < 0) ? -1 : 0);
  uint16_t reverse_pause_ms = params->reverse_pause_ms;
#if SERVO_R01_PRODUCTION_LOOP_TEST && BOARD_TSSOP20_DEBUG_PINS
  if (micro_brake_drive)
  {
    reverse_pause_ms = micro_reverse_pause_ms;
  }
#endif
  bool reverse_pause_completed = false;
  if ((s_reverse_pending_dir != 0) && time_before(now_ms, s_reverse_pause_until_ms))
  {
    if (time_before(now_ms, s_reverse_brake_until_ms))
    {
      s_status.motor_duty = apply_r01_reverse_brake(s_reverse_pending_dir);
    }
    else
    {
      HBridge_Coast();
      s_status.motor_duty = 0;
    }
    s_status.state = SERVO_STATE_DRIVE;
    return;
  }
  if ((s_reverse_pending_dir != 0) && (new_dir == s_reverse_pending_dir))
  {
    reverse_pause_completed = true;
  }
  s_reverse_pending_dir = 0;

  if (!reverse_pause_completed && (new_dir != 0) &&
      (s_last_drive_dir != 0) &&
      (new_dir != s_last_drive_dir) &&
      (reverse_pause_ms > 0U))
  {
    s_reverse_pending_dir = new_dir;
    s_reverse_pause_until_ms = now_ms + reverse_pause_ms;
    s_reverse_brake_until_ms = now_ms + params->reverse_brake_ms;
    if (params->reverse_brake_ms > 0U)
    {
      s_status.motor_duty = apply_r01_reverse_brake(new_dir);
    }
    else
    {
      HBridge_Coast();
      s_status.motor_duty = 0;
    }
    s_status.state = SERVO_STATE_DRIVE;
    return;
  }

  int16_t move = (int16_t)((int32_t)feedback - (int32_t)s_last_feedback);
  if (move < 0)
  {
    move = (int16_t)-move;
  }

  if (Servo_Params_FlagEnabled(SERVO_PARAM_FLAG_OL_PROTECT) &&
      ((duty > (int16_t)params->stall_duty_threshold) ||
       (duty < -(int16_t)params->stall_duty_threshold)) &&
      (move < (int16_t)params->stall_min_move_count))
  {
    /* 大占空比输出但电位器反馈几乎不动，认为可能堵转。 */
    if (s_stall_ms < params->stall_time_ms)
    {
      s_stall_ms++;
    }
    else
    {
      HBridge_Coast();
      s_status.state = SERVO_STATE_STALL_PROTECT;
      s_status.motor_duty = 0;
      s_recover_until_ms = now_ms + params->stall_recovery_ms;
      return;
    }
  }
  else
  {
    s_stall_ms = 0U;
  }
  s_last_feedback = feedback;

#if SERVO_R01_PRODUCTION_LOOP_TEST
  if (duty > SERVO_R01_TEST_MAX_DUTY)
  {
    duty = SERVO_R01_TEST_MAX_DUTY;
  }
  else if (duty < -SERVO_R01_TEST_MAX_DUTY)
  {
    duty = -SERVO_R01_TEST_MAX_DUTY;
  }
  if (duty != 0)
  {
    uint16_t abs_duty = abs_i16(duty);
    g_r01_prod_nonzero_duty_count++;
    g_r01_prod_last_duty = duty;
    if (abs_duty > g_r01_prod_max_abs_duty) g_r01_prod_max_abs_duty = abs_duty;
    if (feedback < g_r01_prod_feedback_min) g_r01_prod_feedback_min = feedback;
    if (feedback > g_r01_prod_feedback_max) g_r01_prod_feedback_max = feedback;
  }
#endif
  HBridge_SetSignedDuty(duty);
#if SERVO_R01_PRODUCTION_LOOP_TEST && BOARD_TSSOP20_DEBUG_PINS
  if (fine_boost_requested && HBridge_GetDuty() != 0 &&
      now_ms != s_r01_prod_fine_pwm_last_ms)
  {
    s_r01_prod_fine_pwm_run_ms =
        (now_ms - s_r01_prod_fine_pwm_last_ms == 1U) ?
        (uint16_t)(s_r01_prod_fine_pwm_run_ms + 1U) : 1U;
    s_r01_prod_fine_pwm_last_ms = now_ms;
    g_r01_prod_fine_pwm_samples++;
    if (micro_drive && g_r01_prod_micro_first_pwm_us == 0U)
      g_r01_prod_micro_first_pwm_us = input_us;
    if (s_r01_prod_fine_pwm_run_ms > g_r01_prod_fine_pwm_longest_ms)
      g_r01_prod_fine_pwm_longest_ms = s_r01_prod_fine_pwm_run_ms;
  }
#endif
  s_last_drive_dir = new_dir;
  s_status.state = SERVO_STATE_DRIVE;
  s_status.motor_duty = duty;
}

ServoStatus Servo_Control_GetStatus(void)
{
  return s_status;
}
