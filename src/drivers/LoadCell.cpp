
#include "LoadCell.h"
#include <math.h>

LoadCell::LoadCell(const LoadCellPins& pins)
    : pins_(pins) {}

// Initialize the HX711 module and tare the scale
void LoadCell::begin(float scaleFactor) {
    hx_.begin(pins_.dtPin, pins_.sckPin);

    setScale(scaleFactor);

    // Allow the sensor and mechanical structure to stabilize
    delay(500);

    if (hx_.wait_ready_timeout(1000)) {
        hx_.tare(10);
    }

    hasValue_ = false;
    filtered_ = 0.0f;
}

// Set the ADC-to-weight conversion factor
void LoadCell::setScale(float scaleFactor) {
    // Prevent division by zero
    if (fabsf(scaleFactor) < 0.0001f) {
        scaleFactor = 1.0f;
    }

    scale_ = scaleFactor;
    hx_.set_scale(scale_);
}

// Read the raw ADC value without tare or scale conversion
bool LoadCell::readRaw(long& raw) {
    if (!hx_.is_ready()) return false;

    raw = hx_.read();
    return true;
}

// Read weight, apply EMA filtering and deadband
bool LoadCell::read(float& grams) {
    if (!hx_.is_ready()) return false;

    float sample = hx_.get_units(1);

    // Reject invalid mathematical values
    if (isnan(sample) || isinf(sample)) return false;

    // Initialize the filter with the first valid sample
    if (!hasValue_) {
        filtered_ = sample;
        hasValue_ = true;
    } else {
        // Exponential Moving Average
        filtered_ = alpha_ * sample
                  + (1.0f - alpha_) * filtered_;
    }

    // Ignore small fluctuations around zero
    grams = (fabsf(filtered_) < deadband_)
            ? 0.0f
            : filtered_;

    return true;
}

// Reset the scale to zero and clear the filter state
void LoadCell::tare() {
    if (hx_.wait_ready_timeout(1000)) {
        hx_.tare(10);

        hasValue_ = false;
        filtered_ = 0.0f;
    }
}

// Calculate the calibration factor using a known weight
float LoadCell::calibrate(float knownWeightGrams) {
    if (fabsf(knownWeightGrams) < 0.1f) {
        return scale_;
    }

    if (hx_.wait_ready_timeout(1000)) {
        // Get averaged ADC value relative to the tare offset
        double netValue = hx_.get_value(15);

        // Calculate ADC counts per gram
        float newScale = static_cast<float>(
            netValue / knownWeightGrams
        );

        setScale(newScale);

        hasValue_ = false;

        return scale_;
    }

    return scale_;
}

void LoadCell::resetFilter(){
    filtered_ = 0.0f;
    hasValue_ = false;
}