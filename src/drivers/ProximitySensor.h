#pragma once
#include <Arduino.h>

struct ProximitySensorPins {
    uint8_t pin;
};

struct ProximitySensorConfig {
    uint8_t activeLevel;
};

class ProximitySensor {    
  public:
    explicit ProximitySensor(const ProximitySensorPins& pins, const ProximitySensorConfig& config);
    void begin();

    void update();
    bool detected() const {
        return now_;
    };
    bool justDetected() const {
        return now_ && !prev_;
    };

  private:
    ProximitySensorPins pins_;
    ProximitySensorConfig cfg_;
    bool now_ = false;
    bool prev_ = false;

#ifdef SIM_SENSORS 
  public:
    void inject() {forced_ = true;}

  private:
    bool forced_ = false;
#endif
};

