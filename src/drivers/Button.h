#pragma once
#include <Arduino.h>

struct ButtonPins{
    uint8_t pin;
    bool activeLow;
};

struct ButtonConfig{
    uint16_t debounceMs;
};

class Button {
  public:
    explicit Button(const ButtonPins& pins, const ButtonConfig& config);
    void begin();
    
    void update(uint32_t now);
    
    
    bool pressed() const { return pressedEvent_; } 
    bool isActive() const {
        return pins_.activeLow ? (stable_ == LOW) : (stable_ == HIGH);
    }

  private:
    ButtonPins pins_;
    ButtonConfig cfg_;
    bool lastRaw_ = HIGH;
    bool stable_ = HIGH;
    uint32_t lastChangeMs_ = 0;
    bool pressedEvent_ = false;
};
