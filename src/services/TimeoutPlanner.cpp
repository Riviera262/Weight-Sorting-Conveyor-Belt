#include "TimeoutPlanner.h"

TimeoutPlanner::TimeoutPlanner(const TimeoutConfig& config ,const float* distMm, uint8_t count)
    :  cfg_(config), distMm_(distMm), count_(count){}

TransitPlan TimeoutPlanner::plan(Bin bin, float grams) const {
    uint8_t i = binIndex(bin);
    
    // Pointer into an array: check the index before dereferencing distMm_[i].
    float dist = (i < count_) ? distMm_[i] : 0.0f;

    float g = grams > 0.0f ? grams : 0.0f;
    float factor = 1.0f - cfg_.slowdownPerGram * g;
    if (factor < cfg_.minSpeedFactor) factor = cfg_.minSpeedFactor;

    float speed = cfg_.beltSpeedMmS * factor;  // mm/s, always > 0 thanks to minSpeedFactor_
    uint32_t expected = cfg_.fixedDelayMs + static_cast<uint32_t>(dist / speed * 1000.0f);

    return TransitPlan{expected, expected + cfg_.marginMs};
}