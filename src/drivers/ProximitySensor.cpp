#include "ProximitySensor.h"

ProximitySensor::ProximitySensor(const ProximitySensorPins& pins, const ProximitySensorConfig& config) 
    : pins_(pins), cfg_(config){} 

void ProximitySensor::begin() {
    pinMode(pins_.pin, INPUT_PULLUP);
    now_ = prev_ = (digitalRead(pins_.pin) == cfg_.activeLevel);
}

void ProximitySensor::update() {
    prev_ = now_;
    
    #ifdef SIM_SENSORS
        if (forced_) {
            now_ = true;
            forced_ = false;
            return;
        }
        now_ = false;

    #else
        now_ = (digitalRead(pins_.pin) == cfg_.activeLevel); //Main run
    
    #endif
}