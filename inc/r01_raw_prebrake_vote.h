#ifndef R01_RAW_PREBRAKE_VOTE_H
#define R01_RAW_PREBRAKE_VOTE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct
{
  uint8_t history;
} R01RawPrebrakeVote;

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
