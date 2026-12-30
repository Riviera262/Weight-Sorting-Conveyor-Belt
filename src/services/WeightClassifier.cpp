#include "WeightClassifier.h"

WeightClassifier::WeightClassifier(const WeightClassifierConfig& config) : cfg_(config){}

Bin WeightClassifier::classify(float grams) const {
  float g = roundf(grams);
  
  if (g < cfg_.minG) { 
    return Bin::Bin1;
  }

  if (g > cfg_.maxG) {
    return Bin::Bin2;
  }

  return Bin::Bin3;
}