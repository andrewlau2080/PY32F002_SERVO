#ifndef R01_RAW_PREBRAKE_VOTE_H
#define R01_RAW_PREBRAKE_VOTE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef SERVO_R01_TEST_MICRO_PREBRAKE_LEAD_ADC
#define SERVO_R01_TEST_MICRO_PREBRAKE_LEAD_ADC 3U
#endif

typedef struct
{
  uint8_t history;
} R01RawPrebrakeVote;

typedef struct
{
  uint8_t history;
} R01RawMotionVote;

static inline uint16_t R01RawMedian3(uint16_t a, uint16_t b, uint16_t c)
{
  if (a > b)
  {
    uint16_t t = a; a = b; b = t;
  }
  if (b > c)
  {
    uint16_t t = b; b = c; c = t;
  }
  if (a > b)
  {
    b = a;
  }
  return b;
}

/* Confirm coarse raw motion from two of three fresh samples at least three
 * counts in the commanded direction. This is only a motion qualifier; the
 * target-proximity vote still decides whether to counter-drive. */
static inline bool R01RawMotionVote_Update(R01RawMotionVote *vote,
                                           int8_t direction,
                                           uint16_t raw_adc,
                                           uint16_t start_raw_adc)
{
  if (vote == NULL)
  {
    return false;
  }
  int32_t travel_along = ((int32_t)raw_adc - (int32_t)start_raw_adc) *
                         (int32_t)direction;
  bool qualifies = ((direction == 1) || (direction == -1)) &&
                   (travel_along >= 3);
  vote->history = (uint8_t)(((uint32_t)vote->history << 1U) |
                            (qualifies ? 1U : 0U));
  vote->history &= 0x07U;
  uint8_t count = (uint8_t)((vote->history & 1U) +
                            ((vote->history >> 1U) & 1U) +
                            ((vote->history >> 2U) & 1U));
  return count >= 2U;
}

static inline void R01RawMotionVote_Reset(R01RawMotionVote *vote)
{
  if (vote != NULL)
  {
    vote->history = 0U;
  }
}

static inline bool R01RawPrebrakeVote_QualifiesSample(int8_t direction,
                                                       uint16_t raw_adc,
                                                       uint16_t start_raw_adc,
                                                       uint16_t target_adc,
                                                       uint32_t elapsed_ms)
{
  if (((direction != 1) && (direction != -1)) || (elapsed_ms < 8U))
  {
    return false;
  }

  int32_t remaining_along = ((int32_t)target_adc - (int32_t)raw_adc) *
                            (int32_t)direction;
  int32_t travel_along = ((int32_t)raw_adc - (int32_t)start_raw_adc) *
                         (int32_t)direction;
  return (remaining_along <=
          (int32_t)SERVO_R01_TEST_MICRO_PREBRAKE_LEAD_ADC) &&
         (travel_along >= 1);
}

static inline bool R01RawPrebrakeVote_IsRapidSample(int8_t direction,
                                                     uint16_t raw_adc,
                                                     uint16_t start_raw_adc,
                                                     uint16_t target_adc,
                                                     uint32_t elapsed_ms)
{
  if (((direction != 1) && (direction != -1)) || (elapsed_ms < 8U))
  {
    return false;
  }

  int32_t remaining_along = ((int32_t)target_adc - (int32_t)raw_adc) *
                            (int32_t)direction;
  int32_t travel_along = ((int32_t)raw_adc - (int32_t)start_raw_adc) *
                         (int32_t)direction;
  /* A single >=6-count move is larger than the static raw noise band seen
   * in the trimmed ADC aggregate; recognize it without waiting for voting. */
  return (remaining_along <=
          (int32_t)SERVO_R01_TEST_MICRO_PREBRAKE_LEAD_ADC) &&
         (travel_along >= 6);
}

static inline bool R01RawPrebrakeVote_ShouldBrake(bool filtered_motion_confirmed,
                                                   bool voted_prebrake,
                                                   bool rapid_prebrake)
{
  return filtered_motion_confirmed && (voted_prebrake || rapid_prebrake);
}

static inline void R01RawPrebrakeVote_Reset(R01RawPrebrakeVote *vote)
{
  if (vote != NULL)
  {
    vote->history = 0U;
  }
}

/* Call once for each fresh ADC batch. Two qualifying batches among the latest
 * three reject a single isolated raw excursion while preserving early notice. */
static inline bool R01RawPrebrakeVote_Update(R01RawPrebrakeVote *vote,
                                              bool qualifying_sample)
{
  if (vote == NULL)
  {
    return false;
  }

  vote->history = (uint8_t)(((uint32_t)vote->history << 1U) |
                            (qualifying_sample ? 1U : 0U));
  vote->history &= 0x07U;
  uint8_t count = (uint8_t)((vote->history & 1U) +
                            ((vote->history >> 1U) & 1U) +
                            ((vote->history >> 2U) & 1U));
  return count >= 2U;
}

#endif
