#pragma once 
#include <Arduino.h>

//3 Bins, 3 different sorting targets
enum class Bin : uint8_t {
    Bin1 = 0, //Lighter than Min (< Min)
    Bin2 = 1, //Heavier than Max (> Max)
    Bin3 = 2  //Acceptable (Min-Max)
};

const uint8_t BIN_COUNT = 3;

inline uint8_t binIndex(Bin b){
    return static_cast<uint8_t>(b);
}

inline uint8_t binNumber(Bin b){
    return binIndex(b) + 1;
}