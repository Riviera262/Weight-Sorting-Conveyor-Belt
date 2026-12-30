#pragma once
#include <stdint.h>
#include "../types.h"

//Result for one item.
struct TransitPlan {
    uint32_t expectedMs;  //expected time from push command to the target bin sensor
    uint32_t allowedMs;   //deadline = expected + margin; past it means JAM
};

struct TimeoutConfig {
    float beltSpeedMmS;
    float slowdownPerGram;
    float minSpeedFactor;
    uint32_t fixedDelayMs;
    uint32_t marginMs;
};

// Formula:
//   factor   = clamp(1 - slowdownPerG * gram, minFactor, 1)
//   speed    = beltSpeed * factor
//   expected = fixedDelay + binDistance / speed
//   deadline = expected + margin
// fixedDelay = time from push command until the item is on the belt
// The timeout starts at the push command (there is no gate sensor anymore)
class TimeoutPlanner {
  public:
    // distMm points to a const array of bin distances (count items)
    TimeoutPlanner(const TimeoutConfig& config, const float* distMm, uint8_t count);

    TransitPlan plan(Bin bin, float grams) const;

 private:
    TimeoutConfig cfg_;
    const float* distMm_;
    uint8_t count_;
};