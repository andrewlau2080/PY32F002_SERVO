#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "r01_raw_prebrake_vote.h"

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

  printf("R01 raw prebrake vote: %d checks, %d failures\n", 7, failures);
  return failures == 0 ? 0 : 1;
}
