#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "r01_raw_prebrake_vote.h"
#include "r01_breakaway_pulse.h"

typedef struct
{
  uint16_t elapsed_ms;
  uint16_t raw_adc;
} Sample;

static int failures;

static void check(const char *name, bool passed)
{
  printf("%s: %s\n", passed ? "PASS" : "FAIL", name);
  if (!passed)
  {
    failures++;
  }
}

int main(void)
{
  static const Sample b5_trace[] = {
      {8U, 3121U}, {12U, 3122U}, {16U, 3123U}, {20U, 3122U}, {24U, 3123U},
      {28U, 3126U}};
  const uint16_t anchor = 3122U;
  const uint16_t target = 3126U;
  R01RawPrebrakeVote vote = {0U};
  R01RawMotionVote motion_vote = {0U};
  int32_t trigger_ms = -1;

  for (uint32_t i = 0U; i < (sizeof(b5_trace) / sizeof(b5_trace[0])); i++)
  {
    const bool eligible = b5_trace[i].elapsed_ms >= 8U &&
        (int32_t)b5_trace[i].raw_adc >= (int32_t)target - 3 &&
        ((int32_t)b5_trace[i].raw_adc - anchor) >= 1;
    if (R01RawPrebrakeVote_Update(&vote, eligible))
    {
      trigger_ms = b5_trace[i].elapsed_ms;
      break;
    }
  }
  check("B5 measured trace moves prebrake from 28 ms to 24 ms",
        trigger_ms == 24);

  static const Sample b6_negative_trace[] = {
      {4U, 2076U}, {8U, 2075U}, {12U, 2075U}, {16U, 2076U},
      {20U, 2075U}, {24U, 2072U}, {28U, 2072U}, {32U, 2072U},
      {36U, 2065U}};
  R01RawPrebrakeVote_Reset(&vote);
  trigger_ms = -1;
  for (uint32_t i = 0U; i < (sizeof(b6_negative_trace) / sizeof(b6_negative_trace[0])); i++)
  {
    const bool eligible = R01RawPrebrakeVote_QualifiesSample(
        -1, b6_negative_trace[i].raw_adc, 2076U, 2071U,
        b6_negative_trace[i].elapsed_ms);
    if (R01RawPrebrakeVote_Update(&vote, eligible))
    {
      trigger_ms = b6_negative_trace[i].elapsed_ms;
      break;
    }
  }
  check("B6 negative trace qualifies mirrored prebrake at 28 ms",
        trigger_ms == 28);

  static const Sample b7_positive_trace[] = {
      {0U, 2056U}, {4U, 2054U}, {8U, 2054U}, {12U, 2055U},
      {16U, 2056U}, {20U, 2056U}, {24U, 2055U}, {28U, 2061U},
      {32U, 2061U}};
  trigger_ms = -1;
  for (uint32_t i = 0U; i < (sizeof(b7_positive_trace) / sizeof(b7_positive_trace[0])); i++)
  {
    if (R01RawPrebrakeVote_IsRapidSample(
            1, b7_positive_trace[i].raw_adc, 2055U, 2059U,
            b7_positive_trace[i].elapsed_ms))
    {
      trigger_ms = b7_positive_trace[i].elapsed_ms;
      break;
    }
  }
  check("B7 positive 6-count jump is detected at 28 ms",
        trigger_ms == 28);

  check("rapid trigger rejects a 5-count change and a lone 1-count noise sample",
        !R01RawPrebrakeVote_IsRapidSample(1, 2060U, 2055U, 2059U, 28U) &&
        !R01RawPrebrakeVote_IsRapidSample(1, 2056U, 2055U, 2059U, 28U));

  check("directional target margin mirrors correctly",
        R01RawPrebrakeVote_QualifiesSample(-1, 2072U, 2076U, 2071U, 24U) &&
        !R01RawPrebrakeVote_QualifiesSample(-1, 2076U, 2076U, 2071U, 24U) &&
        !R01RawPrebrakeVote_QualifiesSample(0, 2072U, 2076U, 2071U, 24U));

  R01RawPrebrakeVote_Reset(&vote);
  check("one isolated raw excursion does not trigger",
        !R01RawPrebrakeVote_Update(&vote, true) &&
        !R01RawPrebrakeVote_Update(&vote, false) &&
        !R01RawPrebrakeVote_Update(&vote, false));

  R01RawPrebrakeVote_Reset(&vote);
  check("two of three fresh qualifying batches trigger",
        !R01RawPrebrakeVote_Update(&vote, true) &&
        !R01RawPrebrakeVote_Update(&vote, false) &&
        R01RawPrebrakeVote_Update(&vote, true));

  check("raw motion requires two directional three-count samples in three",
        !R01RawMotionVote_Update(&motion_vote, 1, 2003U, 2000U) &&
        !R01RawMotionVote_Update(&motion_vote, 1, 2000U, 2000U) &&
        R01RawMotionVote_Update(&motion_vote, 1, 2004U, 2000U));
  R01RawMotionVote_Reset(&motion_vote);
  check("raw motion vote mirrors negative direction and rejects reverse noise",
        !R01RawMotionVote_Update(&motion_vote, -1, 2004U, 2000U) &&
        !R01RawMotionVote_Update(&motion_vote, -1, 1997U, 2000U) &&
        R01RawMotionVote_Update(&motion_vote, -1, 1996U, 2000U));

  check("three-sample raw anchor median rejects a one-sample offset",
        R01RawMedian3(2140U, 2145U, 2141U) == 2141U &&
        R01RawMedian3(2145U, 2140U, 2141U) == 2141U &&
        R01RawMedian3(2140U, 2141U, 2145U) == 2141U);

  check("raw proximity cannot brake before filtered motion is confirmed",
        !R01RawPrebrakeVote_ShouldBrake(false, true, true) &&
        !R01RawPrebrakeVote_ShouldBrake(false, false, true) &&
        R01RawPrebrakeVote_ShouldBrake(true, true, false) &&
        R01RawPrebrakeVote_ShouldBrake(true, false, true));

  check("breakaway kick is limited to the first five milliseconds",
        R01BreakawayPulse_GetDuty(0U, false, 0U) == 330U &&
        R01BreakawayPulse_GetDuty(4U, false, 0U) == 330U &&
        R01BreakawayPulse_GetDuty(5U, false, 0U) == 0U &&
        R01BreakawayPulse_GetDuty(8U, false, 0U) == 0U);

  check("one extra one-millisecond kick is used only if motion is still unconfirmed",
        R01BreakawayPulse_GetDuty(9U, false, 0U) == 330U &&
        R01BreakawayPulse_GetDuty(9U, true, 0U) == 0U &&
        R01BreakawayPulse_GetDuty(10U, false, 0U) == 0U &&
        R01BreakawayPulse_GetDuty(12U, false, 0U) == 0U);

  check("unconfirmed approach alternates four milliseconds on and coast",
        R01BreakawayPulse_GetDuty(13U, false, 0U) == 220U &&
        R01BreakawayPulse_GetDuty(16U, false, 0U) == 220U &&
        R01BreakawayPulse_GetDuty(17U, false, 0U) == 0U &&
        R01BreakawayPulse_GetDuty(20U, false, 0U) == 0U &&
        R01BreakawayPulse_GetDuty(21U, false, 0U) == 220U);

  check("persistent no-motion raises late approach pulses to 260 permille",
        R01BreakawayPulse_GetDuty(28U, false, 0U) == 0U &&
        R01BreakawayPulse_GetDuty(29U, false, 0U) == 260U &&
        R01BreakawayPulse_GetDuty(32U, false, 0U) == 260U &&
        R01BreakawayPulse_GetDuty(33U, false, 0U) == 0U);

  check("confirmed motion gets an observation coast then bounded pulses",
        R01BreakawayPulse_GetDuty(12U, true, 0U) == 0U &&
        R01BreakawayPulse_GetDuty(16U, true, 4U) == 260U &&
        R01BreakawayPulse_GetDuty(19U, true, 7U) == 260U &&
        R01BreakawayPulse_GetDuty(20U, true, 8U) == 0U &&
        R01BreakawayPulse_GetDuty(24U, true, 12U) == 260U);

  check("counter-drive ends after the direction pause plus eight milliseconds",
        R01BreakawayPulse_IsCounterDriveOn(0U, 2U, 8U) &&
        R01BreakawayPulse_IsCounterDriveOn(9U, 2U, 8U) &&
        !R01BreakawayPulse_IsCounterDriveOn(10U, 2U, 8U) &&
        !R01BreakawayPulse_IsCounterDriveOn(14U, 2U, 8U));

  check("micro-step counter-drive is short while larger travel keeps the longer brake",
        R01BreakawayPulse_GetCounterDriveMs(5U) == 2U &&
        R01BreakawayPulse_GetCounterDriveMs(8U) == 2U &&
        R01BreakawayPulse_GetCounterDriveMs(9U) == 8U &&
        R01BreakawayPulse_GetCounterDriveMsForDirection(5U, 1) == 3U &&
        R01BreakawayPulse_GetCounterDriveMsForDirection(5U, -1) == 2U &&
        R01BreakawayPulse_GetCounterDriveMsForDirection(9U, 1) == 8U &&
        R01BreakawayPulse_IsCounterDriveOn(3U, 2U,
            R01BreakawayPulse_GetCounterDriveMsForDirection(5U, -1)) &&
        !R01BreakawayPulse_IsCounterDriveOn(4U, 2U,
            R01BreakawayPulse_GetCounterDriveMsForDirection(5U, -1)) &&
        R01BreakawayPulse_IsCounterDriveOn(4U, 2U,
            R01BreakawayPulse_GetCounterDriveMsForDirection(5U, 1)) &&
        !R01BreakawayPulse_IsCounterDriveOn(5U, 2U,
            R01BreakawayPulse_GetCounterDriveMsForDirection(5U, 1)));

  check("expired drive coasts if feedback never confirmed motion",
        !R01BreakawayPulse_ShouldAbortWithoutMotion(false, false) &&
        R01BreakawayPulse_ShouldAbortWithoutMotion(true, false) &&
        !R01BreakawayPulse_ShouldAbortWithoutMotion(true, true));

  check("raw-only guard coasts without filtered motion confirmation",
        R01BreakawayPulse_ShouldCoastOnRawGuard(2U, false) &&
        !R01BreakawayPulse_ShouldCoastOnRawGuard(2U, true) &&
        !R01BreakawayPulse_ShouldCoastOnRawGuard(1U, false) &&
        !R01BreakawayPulse_ShouldCoastOnRawGuard(3U, false));

  printf("R01 raw prebrake and pulse envelope: %d checks, %d failures\n",
         20, failures);
  return failures == 0 ? 0 : 1;
}
