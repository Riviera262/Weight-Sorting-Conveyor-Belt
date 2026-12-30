#include "Belt.h"

Belt::Belt(const BeltPins& pins) : pins_(pins) {}

//Waiting for start button
void Belt::begin(){
    pinMode(pins_.en, OUTPUT);
    pinMode(pins_.in1, OUTPUT);
    pinMode(pins_.in2, OUTPUT);
    stop();
    Serial.println("Motor is ready");
}

//Only run forward
void Belt::start(uint8_t pwm){
    digitalWrite(pins_.in1, HIGH);
    digitalWrite(pins_.in2, LOW);
    analogWrite(pins_.en, pwm);
    running_ = true;
}

//Must stop supply pwm first, before set LOW on in1 pin
void Belt::stop(){
    analogWrite(pins_.en, 0);
    digitalWrite(pins_.in1, LOW);
    digitalWrite(pins_.in2, LOW);
    running_ = false;
}