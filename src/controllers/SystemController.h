#pragma once
#include <Arduino.h>
#include "../types.h"
#include "../drivers/Belt.h"
#include "../drivers/Button.h"
#include "../drivers/Diverter.h"
#include "../drivers/Display.h"
#include "../drivers/LoadCell.h"
#include "../drivers/ProximitySensor.h"
#include "../services/TimeoutPlanner.h"
#include "../services/WeightClassifier.h"

//Shared devices bundled in one struct so the constructor doesn't take 10 params.
//Members are REFERENCES: the struct doesn't own the devices, it only borrows them
struct Devices {
  Button& start;
  Button& estop;
  LoadCell& loadCell;
  Belt& belt;
  Diverter& pusher;
  Display& display;
};

// SYSTEM STATE MACHINE THE WHOLE PROCESS:
// 
// Off ──(START)──> Starting ──(belt & scale empty, tare)──> Ready
//  ^                  ^                                      │
//  │                  │                                (object detected)
//  │                  │                                      v
//  │                  ├──────── Delivering <──(target bin)── OnBelt <──(weight stable)── Weighing
//  │                  │             │                        │
//  │                  │        (display timeout)             ├──(wrong bin / timeout)──> Jam ─┐
//  │                  │             v                        │                                │
//  │                  │           Ready                      │                                │
//  │                  │                                      │                                │
//  │                  └───────────(START after cleared)──────┴───────────── EStop <───────────┘
//  │                                                                          ^
//  └───────────────────────────(E-STOP from any state)────────────────────────┘

class SystemController {
 public:
  SystemController(const Devices& dev, const WeightClassifier& classifier,
                   const TimeoutPlanner& planner);

  //Register the sensor + servo for one bin. Each bin has EXACTLY one sensor.
  //diverter is a POINTER because it may be absent: bin 3 (pass) uses nullptr,
  //meaning "item goes straight through, no servo acts".
  void attachBin(Bin bin, ProximitySensor& sensor, Diverter* diverter);

  void begin();
  void update(uint32_t now);  // call continuously from loop()

 private:
  enum class State : uint8_t {
    Off, Starting, Ready, Weighing, OnBelt, Delivering, Jam, EStop
  };

  // --- read inputs / update devices ---
  void pollInputs();

  // --- per-state handlers ---
  void handleOff();
  void handleStarting();
  void handleReady();
  void handleWeighing();
  void handleOnBelt();
  void handleDelivering();
  void handleFault();  // shared by Jam and EStop: wait for START to restart

  // --- state transitions ---
  void setState(State s);
  void enterOff();
  void enterStarting();
  void enterReady();
  void enterWeighing(float grams);
  void startTransport(float grams);
  void enterDelivering();
  void enterJam(const char* reason);
  void enterEStop();

  void resetActuators();
  bool weighPollDue();
  bool readWeight(float& g);
  static const char* stateName(State s);

  Devices dev_;
  const WeightClassifier& classifier_;
  const TimeoutPlanner& planner_;

  //Pointer arrays, indexed by binIndex(). nullptr = "none".
  ProximitySensor* binSensor_[BIN_COUNT];
  Diverter* binDiverter_[BIN_COUNT];

  State state_ = State::Off;
  uint32_t now_ = 0;
  uint32_t stateSinceMs_ = 0;
  
  //Data of the item being processed
  float weightG_ = 0.0f;
  Bin bin_ = Bin::Bin3;
  TransitPlan plan_ = {0, 0};
  uint32_t startMs_ = 0;     // push command time = timeout's time zero
  uint32_t transitMs_ = 0;   // actual transit time so far
  bool startingTared_ = false;
  bool interruptedTransport_ = false;
  
  //Weight stability tracking
  float refWeightG_ = 0.0f;
  uint32_t stableSinceMs_ = 0;
  uint32_t lastPollMs_ = 0;
  uint32_t lastLcdMs_ = 0;

  //Manage Diverter
  bool     divertPending_ = false;  // sensor saw the item, waiting for the delay to pass
  uint32_t divertAtMs_    = 0;      // when to fire the diverter
};