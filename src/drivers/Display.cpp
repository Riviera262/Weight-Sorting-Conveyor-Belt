#include "Display.h"
#include <string.h>
#include <stdio.h>

namespace {
    //Clamp negative noise to 0 and round weight to nearest integer gram.
    int toGrams(float g) { 
        if (g > 9999.0f) return 9999;
        if (g < -999.0f) return -999;
        return static_cast<int>(roundf(g)); 
    }

    //Convert milliseconds to 0.1s units, capped at 99.9s (999) for a 16-col screen.
    unsigned toTenths(uint32_t ms) {
        uint32_t t = ms / 100;
        return t > 999 ? 999u : static_cast<unsigned>(t);
    }
}  //namespace

//Pass I2C address and fixed 16x2 geometry to the LCD driver.
Display::Display(const DisplayConfig& config) : lcd_(config.i2cAddr, COLS, 2) {}

void Display::begin() {
    //Reset cached rows before initializing hardware.
    memset(cache_, 0, sizeof(cache_));
    lcd_.init();
    lcd_.backlight();
    lcd_.clear();
}

void Display::printLine(uint8_t row, const char* text) {
    // Pad or truncate to 16 chars so stale characters are overwritten cleanly.
    char padded[COLS + 1];
    uint8_t i = 0;
    for (; i < COLS && text[i] != '\0'; i++) {
        padded[i] = text[i];
    }
    for (; i < COLS; i++) {
        padded[i] = ' ';
    }
    padded[COLS] = '\0';

    // Skip I2C write when the formatted row matches the last rendered frame.
    if (strcmp(padded, cache_[row]) == 0) {
        return;
    }

    strcpy(cache_[row], padded);
    lcd_.setCursor(0, row);
    lcd_.print(padded);
}

void Display::showOff() {
    printLine(0, "SYSTEM OFF");
    printLine(1, "Press START");
}

void Display::showStarting() {
    printLine(0, "START");
    printLine(1, "Initializing...");
}

void Display::showReady(float grams) {
    char buf[COLS + 1];
    snprintf(buf, sizeof(buf), "Load: %dg", toGrams(grams));
    printLine(0, "READY");
    printLine(1, buf);
}

void Display::showWeighing(float grams) {
    char buf[COLS + 1];
    snprintf(buf, sizeof(buf), "W: %dg", toGrams(grams));
    printLine(0, "WEIGHING...");
    printLine(1, buf);
}

void Display::showOnBelt(float grams,Bin bin,uint32_t elapsedMs,uint32_t allowedMs,bool beltOn) {
    // Format elapsed/allowed time as tenths of a second to avoid %f issues.
    unsigned e = toTenths(elapsedMs);
    unsigned a = toTenths(allowedMs);
    char l0[32];  // Oversized buffer before printLine clips to 16 columns.
    char l1[32];

    snprintf(l0, sizeof(l0), "W:%dg -> Bin%u", toGrams(grams), binNumber(bin));
    snprintf(
        l1,
        sizeof(l1),
        "T%u.%u/%u.%us B:%s",
        e / 10,
        e % 10,
        a / 10,
        a % 10,
        beltOn ? "ON" : "OFF");

    printLine(0, l0);
    printLine(1, l1);
}

void Display::showDelivered(Bin bin, uint32_t transitMs, uint32_t allowedMs) {
    unsigned t = toTenths(transitMs);
    unsigned a = toTenths(allowedMs);
    char l0[32];
    char l1[32];

    snprintf(l0, sizeof(l0), "DONE -> Bin%u", binNumber(bin));
    snprintf(l1, sizeof(l1), "T%u.%u/%u.%us", t / 10, t % 10, a / 10, a % 10);

    printLine(0, l0);
    printLine(1, l1);
}

void Display::showJam(const char* reason) {
    printLine(0, "JAM");
    printLine(1, reason);
}

void Display::showRemoveItem() {
    printLine(0, "REMOVE ITEM");
    printLine(1, "from the scale");
}

void Display::showClearBelt() {
    printLine(0, "CLEAR BELT");
    printLine(1, "sensor blocked");
}

void Display::showStop() {
    printLine(0, "STOP");
    printLine(1, "E-STOP pressed");
}

