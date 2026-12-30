#include "Button.h"

Button::Button(const ButtonPins& pins, const ButtonConfig& config)
    : pins_(pins), cfg_(config) {}

//2 buttons can use the same
void Button::begin(){
    //Internal pull-up: unpressed = HIGH, pressed = LOW (prevents floating pin)
    pinMode(pins_.pin, INPUT_PULLUP);
    
    //Anti-hold: ignore button if already held at power-on
    lastRaw_ = stable_ = digitalRead(pins_.pin);
    lastChangeMs_ = millis();
}


void Button::update(uint32_t now){
    //Auto set pressed status = false after new loop
    pressedEvent_ = false;

    //Read raw pin and deboucing.
    bool raw = digitalRead(pins_.pin);
    if(raw != lastRaw_){
        // Signal bounced or changed: restart debounce timer from current timestamp
        lastRaw_ = raw;
        lastChangeMs_ = now;
    }

    if (raw != stable_ && (now - lastChangeMs_)>= cfg_.debounceMs){
        stable_ = raw; 
        if (isActive()) pressedEvent_ = true; 
    }
}
