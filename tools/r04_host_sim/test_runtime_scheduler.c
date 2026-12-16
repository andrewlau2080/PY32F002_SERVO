#include <stdint.h>
#include <stdio.h>
#include "board_time.h"
#include "lcdm_runtime_scheduler.h"

static int check_elapsed(const char *name, uint32_t initial, uint32_t now,
                         uint32_t expected_elapsed, uint32_t expected_last)
{
  uint32_t last = initial;
  uint32_t elapsed = LcdmRuntimeScheduler_ConsumeElapsed(&last, now);
  if (elapsed != expected_elapsed || last != expected_last)
  {
    printf("FAIL: %s elapsed=%lu last=%lu\n", name,
           (unsigned long)elapsed, (unsigned long)last);
    return 1;
  }
  printf("PASS: %s\n", name);
  return 0;
}

static int check_time(const char *name, uint32_t actual, uint32_t expected)
{
  if (actual != expected)
  {
    printf("FAIL: %s actual=%lu expected=%lu\n", name,
           (unsigned long)actual, (unsigned long)expected);
    return 1;
  }
  printf("PASS: %s\n", name);
  return 0;
}

int main(void)
{
  int failures = 0;
  failures += check_elapsed("same tick does not schedule", 10U, 10U, 0U, 10U);
  failures += check_elapsed("one tick schedules one frame", 10U, 11U, 1U, 11U);
  failures += check_elapsed("short delay is represented by real elapsed time",
                            11U, 14U, 3U, 14U);
  failures += check_elapsed("long gap is consumed once for safe overrun handling",
                            14U, 19U, 5U, 19U);
  failures += check_elapsed("tick counter wrap uses unsigned elapsed time",
                            UINT32_MAX - 1U, 1U, 3U, 1U);
  failures += check_time("SysTick pending wrap advances millisecond base",
                         Board_MicrosFromSysTick(100U, 23999U, 24000U, 24U, 1U),
                         101000U);
  failures += check_time("SysTick wrap snapshot remains monotonic",
                         Board_MicrosFromSysTick(100U, 23999U, 24000U, 24U, 1U) -
                         Board_MicrosFromSysTick(100U, 1U, 24000U, 24U, 0U),
                         1U);
  failures += check_time("Q4 timestamp includes pending millisecond",
                         Board_MicrosQ4FromSysTick(100U, 23999U, 24000U, 24U, 1U),
                         1616000U);
  failures += check_time("pending timestamp handles HAL tick wrap",
                         Board_MicrosFromSysTick(UINT32_MAX, 23999U, 24000U, 24U, 1U),
                         0U);
  failures += check_time("zero divider fails to millisecond boundary",
                         Board_MicrosFromSysTick(7U, 0U, 24000U, 0U, 1U),
                         8000U);
  printf("%d failure(s)\n", failures);
  return (failures == 0) ? 0 : 1;
}
