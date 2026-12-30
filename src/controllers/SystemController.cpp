#include "SystemController.h"
#include <math.h>
#include <stdio.h>
#include "../config.h"

SystemController::SystemController(const Devices& dev, const WeightClassifier& classifier,
                                   const TimeoutPlanner& planner)
    : dev_(dev),
      classifier_(classifier),
      planner_(planner),
      binSensor_{nullptr, nullptr, nullptr},
      binDiverter_{nullptr, nullptr, nullptr} {}

void SystemController::attachBin(Bin bin, ProximitySensor& sensor, Diverter* diverter) {
  uint8_t i = binIndex(bin);
  binSensor_[i] = &sensor;  // & = take sensor's address to store in the pointer
  binDiverter_[i] = diverter;
}

void SystemController::begin() {
  dev_.display.begin();
  dev_.display.showOff(); 
  dev_.start.begin();
  dev_.estop.begin();
  dev_.belt.begin();
  dev_.pusher.begin();
  for (uint8_t i = 0; i < BIN_COUNT; ++i) {
    if (binSensor_[i] != nullptr) binSensor_[i]->begin();
    if (binDiverter_[i] != nullptr) binDiverter_[i]->begin();
  }

  dev_.loadCell.begin(cfg::LOADCELL_SCALE);
  enterOff();
}

// ------------------------------------------------------------
// Main loop
// ------------------------------------------------------------
void SystemController::update(uint32_t now) {
  now_ = now;
  pollInputs();

  //E-STOP has top priority: check it BEFORE any per-state logic.
  if (dev_.estop.isActive() && state_ != State::EStop) {
    enterEStop();
    return;
  }

  if (state_ == State::Starting || state_ == State::Ready || state_ == State::Weighing) {
    for (uint8_t i = 0; i < BIN_COUNT; i++) {
      if (binSensor_[i] != nullptr && binSensor_[i]->justDetected()) {
        enterJam("UNEXPECTED ITEM");
        return;
      }
    }
  }

  switch (state_) {
    case State::Off:        handleOff(); break;
    case State::Starting:   handleStarting(); break;
    case State::Ready:      handleReady(); break;
    case State::Weighing:   handleWeighing(); break;
    case State::OnBelt:     handleOnBelt(); break;
    case State::Delivering: handleDelivering(); break;
    case State::Jam:
    case State::EStop:      handleFault(); break;
  }
}

void SystemController::pollInputs() {
  dev_.start.update(now_);
  dev_.estop.update(now_);
  dev_.pusher.update(now_);
  for (uint8_t i = 0; i < BIN_COUNT; i++) {
    if (binSensor_[i] != nullptr) binSensor_[i]->update();
    if (binDiverter_[i] != nullptr) binDiverter_[i]->update(now_);
  }
}

// ------------------------------------------------------------
// Handlers
// ------------------------------------------------------------
void SystemController::handleOff() {
  if (dev_.start.pressed()) enterStarting();
}

void SystemController::handleStarting() {
  if (now_ - stateSinceMs_ < cfg::STARTING_SHOW_MS) return;

  //The Belt must be empty(process only 1 object per request)
  for (uint8_t i = 0; i < BIN_COUNT; i++) {
    if (binSensor_[i] != nullptr && binSensor_[i]->detected()){
      dev_.display.showClearBelt();
      return;
    }
  }

  //The scale must be empty, before tare it
  if (!weighPollDue()) return;
  float g;
  if (!dev_.loadCell.read(g)) return;

  if (fabsf(g) >= cfg::OBJECT_DETECT_G) {
    if (g > 0) {
      dev_.display.showRemoveItem();
    } else {
      // If the number is negative, allow the scale to tare(if -500g on screen-> 0g)
      dev_.loadCell.tare();
    }
    return;
  }

  dev_.loadCell.tare();
  enterReady();
}

void SystemController::handleReady() {
  //If status "READY" && startBtn is pressed -> tare the scale 
  if (dev_.start.pressed()) {
    dev_.loadCell.tare();
    dev_.display.showReady(0.0f);
    lastPollMs_ = now_;
    return;
  }

  //Check 
  static uint32_t lastDbg = 0;
  if (cfg::DEBUG_SERIAL && now_ - lastDbg > 500) {
    lastDbg = now_;
    float g = -1;
    bool ok = dev_.loadCell.read(g);
    Serial.print(F("[loadcell] ok="));
    Serial.print(ok);
    Serial.print(F(" g="));
    Serial.println(g);
  }
  
  if (!weighPollDue()) {
    return;
  }

  float g;
  if (!dev_.loadCell.read(g)) {
    return;
  }

  dev_.display.showReady(g);
  if (g >= cfg::OBJECT_DETECT_G) enterWeighing(g);
}

void SystemController::handleWeighing() {
  if (!weighPollDue()) {
    return;
  }

  float g;
  
  if (!dev_.loadCell.read(g)) { 
    return;
  }

  if (g < cfg::OBJECT_DETECT_G) {  // item was removed
    enterReady();
    return;
  }

  // Lock the weight only after it stays steady long enough (a just-placed item still wobbles).
  if (fabsf(g - refWeightG_) > cfg::SETTLE_WINDOW_G) {
    refWeightG_ = g;
    stableSinceMs_ = now_;
  } else if (now_ - stableSinceMs_ >= cfg::SETTLE_TIME_MS) {
    startTransport(g);
    return;
  }
  dev_.display.showWeighing(g);
}

void SystemController::handleOnBelt() {
  uint32_t elapsed = now_ - startMs_;
  uint8_t dest = binIndex(bin_);
  Diverter* d = binDiverter_[dest];

  // 1) Item reached the target bin's sensor -> schedule the diverter (or finish if bin has none).
  ProximitySensor* target = binSensor_[dest];
  if (!divertPending_ && target != nullptr && target->justDetected()) {
    transitMs_ = elapsed;
    if (d == nullptr) {            // bin 3: nothing to push
      enterDelivering();
      return;
    }
    divertPending_ = true;
    divertAtMs_ = now_ + cfg::DIVERT_DELAY_MS;
    // fall through: keep belt running, keep checking the safety conditions below
  }

  // 1b) Delay is over -> push now.
  if (divertPending_ && (int32_t)(now_ - divertAtMs_) >= 0) {
    divertPending_ = false;
    d->trigger(now_);
    enterDelivering();
    return;
  }

  // 2) Item hit a sensor AFTER the target = slipped past, servo failed to divert it.
  for (uint8_t i = dest + 1; i < BIN_COUNT; i++) {
    if (binSensor_[i] != nullptr && binSensor_[i]->justDetected()) {
      divertPending_ = false;
      enterJam("MISSED BIN");
      return;
    }
  }

  // 3) Past the deadline? (skipped while waiting for the diverter delay)
  if (!divertPending_ && elapsed > plan_.allowedMs) {
    char reason[17];
    snprintf(reason, sizeof(reason), "TIMEOUT Bin%u", binNumber(bin_));
    enterJam(reason);
    return;
  }

  if (now_ - lastLcdMs_ >= cfg::LCD_REFRESH_MS) {
    lastLcdMs_ = now_;
    dev_.display.showOnBelt(weightG_, bin_, elapsed, plan_.allowedMs, dev_.belt.running());
  }
}
void SystemController::handleDelivering() {
  Diverter* d = binDiverter_[binIndex(bin_)];
  bool keepBeltRunning = false;

  if (d != nullptr) {
    //For Bin 1 and Bin 2: keep the belt running until the diverter finishes.
    keepBeltRunning = d->busy();
  } else {
    //For Bin 3 (no diverter): keep the belt running for an extra 2 seconds after detection.
    keepBeltRunning = (now_ - stateSinceMs_ < cfg::BIN3_RUN_EXTRA_MS);
  }

  if (!keepBeltRunning && dev_.belt.running()) {
    dev_.belt.stop();
  }

  if (now_ - stateSinceMs_ >= cfg::DELIVER_SHOW_MS) {
    //Ensure the belt stops before returning to Ready.
    //This also handles cases where DELIVER_SHOW_MS <= BIN3_RUN_EXTRA_MS.
    if (dev_.belt.running()) dev_.belt.stop();
    enterReady();
  }
}

void SystemController::handleFault() {
  //START = "fault handled, restart"
  if (dev_.start.pressed() && !dev_.estop.isActive()) {
    if (interruptedTransport_) {
      dev_.loadCell.resetFilter();
      interruptedTransport_ = false;
    }
    enterStarting();  
  }
}

// ------------------------------------------------------------
// State transitions
// ------------------------------------------------------------
void SystemController::setState(State s) {
  state_ = s;
  stateSinceMs_ = now_;
  if (cfg::DEBUG_SERIAL) {
    Serial.print(F("[state] "));
    Serial.println(stateName(s));
  }
}

void SystemController::enterOff() {
  dev_.belt.stop();
  resetActuators();
  dev_.display.showOff();
  setState(State::Off);
}

void SystemController::enterStarting() {
  dev_.belt.stop();
  resetActuators();
  dev_.display.showStarting();
  setState(State::Starting);
}

void SystemController::enterReady() {
  dev_.belt.stop();
  lastPollMs_ = now_;
  dev_.display.showReady(0.0f);
  setState(State::Ready);
}

void SystemController::enterWeighing(float grams) {
  refWeightG_ = grams;
  stableSinceMs_ = now_;
  dev_.display.showWeighing(grams);
  setState(State::Weighing);
}

void SystemController::startTransport(float grams) {
  weightG_ = grams;
  bin_ = classifier_.classify(grams);
  plan_ = planner_.plan(bin_, grams);

  if (cfg::DEBUG_SERIAL) {
    Serial.print(F("[weigh] "));
    Serial.print(grams);
    Serial.print(F("g -> Bin"));
    Serial.print(binNumber(bin_));
    Serial.print(F(" expected="));
    Serial.print(plan_.expectedMs);
    Serial.print(F("ms allowed="));
    Serial.print(plan_.allowedMs);
    Serial.println(F("ms"));
  }

  dev_.belt.start(cfg::BELT_PWM);
  dev_.pusher.trigger(now_);
  startMs_ = now_;  //timeout's time zero: the push command
  lastLcdMs_ = 0;   //redraw LCD on the next loop
  setState(State::OnBelt);
}

void SystemController::enterDelivering() {
  dev_.display.showDelivered(bin_, transitMs_, plan_.allowedMs);
  setState(State::Delivering);
}

void SystemController::enterJam(const char* reason) {
  dev_.belt.stop();
  resetActuators();
  dev_.display.showJam(reason);
  setState(State::Jam);
}

void SystemController::enterEStop() {
  interruptedTransport_ = (state_ == State::OnBelt || state_ == State::Delivering);

  dev_.belt.stop();
  resetActuators();
  dev_.display.showStop();
  setState(State::EStop);
}

// ------------------------------------------------------------
// Helpers
// ------------------------------------------------------------
void SystemController::resetActuators() {
  dev_.pusher.reset();
  for (uint8_t i = 0; i < BIN_COUNT; i++) {
    if (binDiverter_[i] != nullptr) binDiverter_[i]->reset();
  }
}

bool SystemController::weighPollDue() {
  if (now_ - lastPollMs_ < cfg::WEIGH_POLL_MS) return false;
  lastPollMs_ = now_;
  return true;
}

const char* SystemController::stateName(State s) {
  switch (s) {
    case State::Off:        return "Off";
    case State::Starting:   return "Starting";
    case State::Ready:      return "Ready";
    case State::Weighing:   return "Weighing";
    case State::OnBelt:     return "OnBelt";
    case State::Delivering: return "Delivering";
    case State::Jam:        return "Jam";
    case State::EStop:      return "EStop";
  }
  return "?";
}