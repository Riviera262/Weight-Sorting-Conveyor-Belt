#include "Diverter.h"

Diverter::Diverter(const DiverterPins& pins, const DiverterConfig& config) 
    : pins_(pins), cfg_(config) {}

void Diverter::begin() {
    servo_.attach(pins_.pin);
    servo_.write(cfg_.restDeg);
}

void Diverter::trigger(uint32_t now) {
  servo_.write(cfg_.activeDeg);
  active_ = true;
  triggeredAtMs_ = now;
}

void Diverter::update(uint32_t now) {
  if (active_ && (now - triggeredAtMs_) >= cfg_.holdMs) {
    servo_.write(cfg_.restDeg);
    active_ = false;
  }
}

void Diverter::reset() {
    servo_.write(cfg_.restDeg);
    active_ = false;
}
