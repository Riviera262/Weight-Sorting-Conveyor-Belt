#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
  pin_t out;
  uint32_t object_detected_attr;
  timer_t poll_timer;
} chip_state_t;

static void update_output(chip_state_t *chip) {
  // E18-D80NK is commonly used with an NPN open-collector output:
  // object detected -> transistor pulls OUT to GND (LOW)
  // no object       -> transistor is OFF, OUT is released (high impedance)
  //
  // The Arduino side should use INPUT_PULLUP (or an external pull-up).
  if (attr_read(chip->object_detected_attr) != 0) {
    pin_mode(chip->out, OUTPUT_LOW);
  } else {
    pin_mode(chip->out, INPUT);
  }
}

void chip_timer_callback(void *user_data) {
  chip_state_t *chip = (chip_state_t *)user_data;
  update_output(chip);
}

void chip_init(void) {
  chip_state_t *chip = (chip_state_t *)malloc(sizeof(chip_state_t));
  if (!chip) {
    return;
  }

  chip->out = pin_init("OUT", INPUT);
  chip->object_detected_attr = attr_init("objectDetected", 0);

  const timer_config_t timer_config = {
    .callback = chip_timer_callback,
    .user_data = chip,
  };
  chip->poll_timer = timer_init(&timer_config);

  update_output(chip);
  timer_start(chip->poll_timer, 1000, true);
}