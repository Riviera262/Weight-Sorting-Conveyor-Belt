#pragma once
#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "../types.h"

//I2C address, not pins 
struct DisplayConfig{
    uint8_t i2cAddr;
};

class Display {
  public:
    //Prevent implicit conversion from a raw I2C address byte.
    explicit Display(const DisplayConfig& pins);
    //Initialize LCD hardware and clear display cache 
    void begin();

    //Screen renderers for each system state
    void showOff();
    void showStarting();
    void showReady(float grams);
    void showWeighing(float grams);
    void showOnBelt(float grams, Bin bin, uint32_t elapsedMs, uint32_t allowedMs, bool BeltOn);
    void showDelivered(Bin bin, uint32_t transitMs, uint32_t allowedMs);
    void showJam(const char* reason);
    void showRemoveItem();
    void showClearBelt();
    void showStop();

  private:
    //Fixed character width of a 16x2 LCD row
    static const uint8_t COLS = 16;
    
    //Format and write a single row only when content changes
    void printLine(uint8_t row, const char* text);

    //Underlying I2C LCD driver instance.
    LiquidCrystal_I2C lcd_;

    //Cached text for 2 rows (+1 byte for null terminator '\0').
    char cache_[2][COLS + 1];
};