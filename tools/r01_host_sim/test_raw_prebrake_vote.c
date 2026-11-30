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

  printf("R01 raw prebrake vote: %d checks, %d failures\n", 3, failures);
  return failures == 0 ? 0 : 1;
}
