// WeightClassifier.h
#pragma once
#include "../types.h"

struct WeightClassifierConfig{
    float minG; 
    float maxG;
};

//Pure business logic: no hardware, no millis(), no Serial.
class WeightClassifier {
  public:
    explicit WeightClassifier(const WeightClassifierConfig& config);

    //< min -> Bin1, > max -> Bin2, otherwise (including == min/max) -> Bin3.
    Bin classify(float grams) const;

  private:
    WeightClassifierConfig cfg_;
};