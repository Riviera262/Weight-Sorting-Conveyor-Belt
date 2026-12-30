
#pragma once

#include <Arduino.h>
#include <HX711.h>

// Hardware pin configuration
struct LoadCellPins {
    uint8_t dtPin;
    uint8_t sckPin;
};

class LoadCell {
public:
    explicit LoadCell(const LoadCellPins& pins);

    // Initialize HX711, set calibration factor and tare
    void begin(float scaleFactor);

    // Read filtered weight in grams (non-blocking readiness check)
    bool read(float& grams);

    // Read raw ADC value without tare or scale conversion
    bool readRaw(long& raw);

    // Reset the current weight as zero
    void tare();

    // Calibrate using a known reference weight in grams
    float calibrate(float knownWeightGrams);

    // Update the ADC-to-weight conversion factor
    void setScale(float scaleFactor);

    //Anti filter being kept => load cell mistaked it and printed out "REMOVE ITEM" status
    void resetFilter();

private:
    LoadCellPins pins_;
    HX711 hx_;

    // Calibration factor (ADC counts per gram)
    float scale_ = 420.0f;

    // EMA filter state
    float filtered_ = 0.0f;
    bool hasValue_ = false;

    // Signal processing parameters
    float alpha_ = 0.25f;
    float deadband_ = 1.0f;
};
