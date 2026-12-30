#include "wokwi-api.h"
#include <stdint.h>
#include <stdlib.h>
#include <math.h>

/*
 * Educational DC motor model for Wokwi.
 * OUT1 and OUT2 are analog motor-terminal voltages from an H-bridge model.
 * This is a behavioral approximation, not an electrical/mechanical SPICE model.
 */

typedef struct {
  pin_t out1;
  pin_t out2;
  buffer_t fb;
  uint32_t width;
  uint32_t height;
  float rpm;
  float angle;
} motor_t;

typedef struct { uint8_t r, g, b, a; } rgba_t;

static void put_pixel(motor_t *m, int x, int y, rgba_t c) {
  if (x < 0 || y < 0 || x >= (int)m->width || y >= (int)m->height) return;
  uint32_t offset = ((uint32_t)y * m->width + (uint32_t)x) * 4;
  buffer_write(m->fb, offset, &c, sizeof(c));
}

static void draw_frame(motor_t *m, float vdiff) {
  rgba_t bg = {245, 247, 250, 255};
  rgba_t ring = {75, 85, 99, 255};
  rgba_t rotor = {30, 110, 180, 255};
  rgba_t hub = {35, 40, 48, 255};
  rgba_t mark = {230, 120, 35, 255};

  int cx = (int)m->width / 2;
  int cy = (int)m->height / 2;
  int radius = 34;

  for (int y = 0; y < (int)m->height; y++) {
    for (int x = 0; x < (int)m->width; x++) {
      put_pixel(m, x, y, bg);
      int dx = x - cx, dy = y - cy;
      int d2 = dx * dx + dy * dy;
      if (d2 >= 29 * 29 && d2 <= 34 * 34) put_pixel(m, x, y, ring);
      if (d2 <= 7 * 7) put_pixel(m, x, y, hub);
    }
  }

  /* Three rotor arms. The changing angle gives a visible rotation animation. */
  if (fabsf(vdiff) > 0.15f) {
    for (int arm = 0; arm < 3; arm++) {
      float a = m->angle + arm * 2.0943951f;
      float dx = cosf(a), dy = sinf(a);
      for (int r = 8; r <= 29; r++) {
        int x = cx + (int)(dx * r);
        int y = cy + (int)(dy * r);
        put_pixel(m, x, y, rotor);
        put_pixel(m, x + 1, y, rotor);
      }
      int mx = cx + (int)(dx * 29);
      int my = cy + (int)(dy * 29);
      put_pixel(m, mx, my, mark);
    }
  }
}

static void motor_tick(void *user_data) {
  motor_t *m = (motor_t *)user_data;

  float v1 = pin_adc_read(m->out1);
  float v2 = pin_adc_read(m->out2);
  float vdiff = v1 - v2;

  /*
   * Provisional calibration only:
   * 12 V differential -> approximately 120 RPM.
   * Replace after the actual JGB37-555 RPM variant is known.
   */
  float target_rpm = (vdiff / 12.0f) * 120.0f;
  if (target_rpm > 120.0f) target_rpm = 120.0f;
  if (target_rpm < -120.0f) target_rpm = -120.0f;

  /* First-order inertia: motor speed approaches target gradually. */
  m->rpm += (target_rpm - m->rpm) * 0.08f;

  /* Timer period is 10 ms. Convert RPM to radians advanced per tick. */
  m->angle += (m->rpm * 6.0f) * 0.01f * 0.0174532925f;
  if (m->angle > 6.2831853f) m->angle -= 6.2831853f;
  if (m->angle < 0.0f) m->angle += 6.2831853f;

  draw_frame(m, vdiff);
}

void chip_init(void) {
  motor_t *m = (motor_t *)calloc(1, sizeof(motor_t));
  m->out1 = pin_init("OUT1", ANALOG);
  m->out2 = pin_init("OUT2", ANALOG);
  m->fb = framebuffer_init(&m->width, &m->height);

  const timer_config_t config = {
    .callback = motor_tick,
    .user_data = m,
  };
  timer_t timer = timer_init(&config);
  timer_start(timer, 10000, true);

  draw_frame(m, 0.0f);
}