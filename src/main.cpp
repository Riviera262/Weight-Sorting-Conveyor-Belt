#include <Arduino.h>

#include "config.h"
#include "controllers/SystemController.h"
#include "drivers/Belt.h"
#include "drivers/Button.h"
#include "drivers/Diverter.h"
#include "drivers/Display.h"
#include "drivers/LoadCell.h"
#include "drivers/ProximitySensor.h"
#include "services/TimeoutPlanner.h"
#include "services/WeightClassifier.h"

// main.cpp does one thing: create the objects and wire them together

// --- Drivers ---
LoadCell loadCell(LoadCellPins{pin::HX711_DT, pin::HX711_SCK });
Belt belt(BeltPins{pin::MOTOR_EN, pin::MOTOR_IN1, pin::MOTOR_IN2});
Diverter pusher(DiverterPins{pin::SERVO_PUSHER}, DiverterConfig{cfg::PUSHER_REST_DEG, cfg::PUSHER_PUSH_DEG, cfg::PUSHER_HOLD_MS});
Diverter diverter1(DiverterPins{pin::SERVO_BIN1}, DiverterConfig{cfg::DIVERTER_REST_DEG, cfg::DIVERTER_PUSH_DEG, cfg::DIVERTER_HOLD_MS});
Diverter diverter2(DiverterPins{pin::SERVO_BIN2},DiverterConfig{cfg::DIVERTER_REST_DEG, cfg::DIVERTER_PUSH_DEG, cfg::DIVERTER_HOLD_MS});
ProximitySensor sensorBin1(ProximitySensorPins{pin::PROX_SENSOR_BIN1}, ProximitySensorConfig{cfg::SENSOR_ACTIVE_LEVEL});
ProximitySensor sensorBin2(ProximitySensorPins{pin::PROX_SENSOR_BIN2}, ProximitySensorConfig{cfg::SENSOR_ACTIVE_LEVEL});
ProximitySensor sensorBin3(ProximitySensorPins{pin::PROX_SENSOR_BIN3}, ProximitySensorConfig{cfg::SENSOR_ACTIVE_LEVEL});
Button btnStart(ButtonPins{pin::BTN_START, true},  ButtonConfig{30});  // 23-24, NO
Button btnEstop(ButtonPins{pin::BTN_ESTOP, false}, ButtonConfig{10});  // 11-12, NC, False if real build
Display display(DisplayConfig{cfg::LCD_ADDR});

// --- Services ---
WeightClassifier classifier(WeightClassifierConfig{cfg::WEIGHT_MIN_G, cfg::WEIGHT_MAX_G});
TimeoutPlanner planner(TimeoutConfig{cfg::BELT_SPEED_MM_S, cfg::SLOWDOWN_PER_GRAM,
                       cfg::MIN_SPEED_FACTOR, cfg::PUSH_TO_BELT_MS, cfg::TIMEOUT_MARGIN_MS},cfg::DIST_BIN_MM, BIN_COUNT);

// --- Controller ---
SystemController controller(Devices{btnStart, btnEstop, loadCell, belt, pusher, display},
    classifier, planner);

void setup() {
  if (cfg::DEBUG_SERIAL) Serial.begin(115200);

  controller.attachBin(Bin::Bin1, sensorBin1, &diverter1);  // &diverter1: pass the address
  controller.attachBin(Bin::Bin2, sensorBin2, &diverter2);
  controller.attachBin(Bin::Bin3, sensorBin3, nullptr);     // bin 3: has a sensor, no servo
  controller.begin();
}

void loop() {
  #ifdef SIM_SENSORS
    if (Serial.available()) {
      char c = Serial.read();
      if (c == '1') sensorBin1.inject();
      if (c == '2') sensorBin2.inject();
      if (c == '3') sensorBin3.inject(); 
    }
  #endif
  
  //Main run
  controller.update(millis());
}