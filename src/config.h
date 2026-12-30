#pragma once
#include <Arduino.h>
#include "types.h"

namespace pin {
    //Load Cell
    constexpr uint8_t HX711_SCK = 2;
    constexpr uint8_t HX711_DT = 3;

    //Pusher
    constexpr uint8_t SERVO_PUSHER = 4; 
    
    //Motor
    constexpr uint8_t MOTOR_EN = 5;
    constexpr uint8_t MOTOR_IN1 = 6;
    constexpr uint8_t MOTOR_IN2 = 7;

    //Diverter
    constexpr uint8_t SERVO_BIN1 = 8;
    constexpr uint8_t SERVO_BIN2 = 9;

    //IR Sensor
    constexpr uint8_t PROX_SENSOR_BIN1 = 10;
    constexpr uint8_t PROX_SENSOR_BIN2 = 11;
    constexpr uint8_t PROX_SENSOR_BIN3 = 12;

    //Buttons
    constexpr uint8_t BTN_START = A0;
    constexpr uint8_t BTN_ESTOP = A1;
}

namespace cfg {
    //Weight sorter
    constexpr float WEIGHT_MIN_G = 100.0f;
    constexpr float WEIGHT_MAX_G = 200.0f;

    //Scale
    #ifdef SIM_SENSORS
        constexpr float LOADCELL_SCALE = 0.42f;     //Simulated logic hardware
    #else
        constexpr float LOADCELL_SCALE = -407.0f;   //Real physical hardware run(May need to change, signed depend on A+, A- wwiring)
    #endif
    constexpr float OBJECT_DETECT_G = 20.0f;
    constexpr float SETTLE_WINDOW_G = 5.0f;
    constexpr uint32_t SETTLE_TIME_MS = 1500;
    constexpr uint32_t WEIGH_POLL_MS = 20;

    //Conveyor belt 
    constexpr uint8_t BELT_PWM = 220;

    //Timeout
    constexpr float DIST_BIN_MM[BIN_COUNT] = {180.0f, 350.0f, 550.0f}; //Distance each bins
    constexpr float BELT_SPEED_MM_S = 50.0f;   
    constexpr float SLOWDOWN_PER_GRAM = 0.0003f;    //May need to change
    constexpr float MIN_SPEED_FACTOR = 0.5f; 
    constexpr uint32_t PUSH_TO_BELT_MS = 1000;
    constexpr uint32_t TIMEOUT_MARGIN_MS = 2000;

    //Servo 
    constexpr uint8_t PUSHER_REST_DEG = 0;
    constexpr uint8_t PUSHER_PUSH_DEG = 180;
    constexpr uint16_t PUSHER_HOLD_MS = 1500;
    constexpr uint8_t DIVERTER_REST_DEG = 0;
    constexpr uint8_t DIVERTER_PUSH_DEG = 50;
    constexpr uint16_t DIVERTER_HOLD_MS = 2500;
    constexpr uint32_t DIVERT_DELAY_MS = 800;
    
    //Proximity sensor
    constexpr uint8_t SENSOR_ACTIVE_LEVEL = LOW;
    constexpr uint32_t BIN3_RUN_EXTRA_MS = 2000;    //Extra time allowed for the belt to make the object reach to bin3
    
    constexpr uint8_t LCD_ADDR = 0x27;
    constexpr uint32_t STARTING_SHOW_MS = 1000;
    constexpr uint32_t DELIVER_SHOW_MS = 1500;
    constexpr uint32_t LCD_REFRESH_MS = 200;

    #ifdef SIM_SENSORS
        constexpr bool DEBUG_SERIAL = true;
    #else
        constexpr bool DEBUG_SERIAL = false;    // Main one
    #endif
}