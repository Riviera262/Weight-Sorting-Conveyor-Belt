#pragma once
#include <Arduino.h>

//Pins for L298N module(Forward only)
struct BeltPins {
    uint8_t en;
    uint8_t in1;
    uint8_t in2;
};

class Belt {
  public: 
    explicit Belt(const BeltPins& pins);
    void begin();
    
    void start(uint8_t pwm);
    void stop();

    bool running() const {
        return running_;
    }

  private:
    BeltPins pins_;
    bool running_ = false;
};