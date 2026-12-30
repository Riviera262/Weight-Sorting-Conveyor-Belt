#pragma once
#include <Arduino.h>
#include <Servo.h>

struct DiverterPins{
    uint8_t pin;
};

struct DiverterConfig{
    uint8_t restDeg;
    uint8_t activeDeg;
    uint16_t holdMs;
};

class Diverter {
  public:
    explicit Diverter(const DiverterPins& pins, const DiverterConfig& cfg);
    void begin();
    
    void trigger(uint32_t now);
    void update(uint32_t now); 
    void reset();

    bool busy() const {
        return active_;
    }

  private:
    Servo servo_;
    DiverterPins pins_;
    DiverterConfig cfg_;
    bool active_ = false;
    uint32_t triggeredAtMs_ = 0;
};
