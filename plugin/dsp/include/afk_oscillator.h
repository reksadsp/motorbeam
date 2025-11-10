#pragma once

#include <algorithm>
#include "afk_types.h"

#ifdef ESP_PLATFORM
    #include "esp_system.h"
#else
	#include "pluginterfaces/base/ftypes.h"
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
#endif

constexpr float M_PI_F = 3.14159265358979323846f;

extern Sample16_t sinLUT[1024];
extern Sample16_t triLUT[1024];

template<class SamplePrecision>
class Oscillator {
public:
    bool embedded = false;
    Oscillator(bool embedded = false) : embedded(embedded) {}
    ~Oscillator() {
    }
    // Initialize oscillator with sample rate and frequency
    void initialize(FloatType sampleRate, FloatType frequency) {
        setSampleRate(sampleRate);
        setFrequency(frequency);
        reset();
        // Calculate phase / index increment based on frequency and sample rate
        phaseIncrement = 2.0f * M_PI_F * frequency / sampleRate;
        lutIndexIncrement = static_cast<int32_t>(LUT_SIZE * frequency / sampleRate);
    }
    // Set/get sample rate
    void setSampleRate(FloatType newSampleRate) {
        sampleRate = newSampleRate;
        updatePhaseIncrement();
        updateIndexIncrement();
    }
    FloatType getSampleRate() const {
        return sampleRate;
    }
    // Set/get frequency
    void setFrequency(FloatType newFrequency) {
        frequency = newFrequency;
        updatePhaseIncrement();
        updateIndexIncrement();
    }
    FloatType getFrequency() const {
        return frequency;
    }
    // Set/get waveshape (0.0 = sine, 1.0 = triangle)
    void setWaveshape(SamplePrecision shape) {
        waveshape = std::clamp(shape, static_cast<SamplePrecision>(0.0), static_cast<SamplePrecision>(1.0));
    }
    SamplePrecision getWaveshape() const {
        return waveshape;
    }
    // Get a single sample without incrementing phase
    SamplePrecision getSample() {
        return processAudioSample();
    }
    // Fill a buffer with samples without incrementing phase
    void fillBuffer(SamplePrecision* buffer, int32_t size) {
        for (int i = 0; i < size; ++i) {
            buffer[i] = processAudioSample();
        }
    }
    // Increment phase
    void incrementPhase() {
        if (embedded) {
            // For fixed-point case (Sample16_t), use LUT index
            lutIndex += lutIndexIncrement;
            if (lutIndex >= LUT_SIZE) lutIndex -= LUT_SIZE;
        } else {
            // For floating-point case, calculate phase increment based on frequency
            phase += phaseIncrement;
            if (phase >= 2.0f * M_PI_F) phase -= 2.0f * M_PI_F;
        }
    }
    void reset() {
        lutIndex = 0;
        phase = 0;
    }
private:
    FloatType sampleRate = 48000.0f;
    FloatType frequency = 440.0f;
    SamplePrecision waveshape = SamplePrecision(0.0);  // 0.0 = sine, 1.0 = triangle
    int32_t lutIndex = 0;
    int32_t lutIndexIncrement = 0;
    FloatType phase = 0.0f;
    FloatType phaseIncrement = 0.0f;
    // Update phase/index increments when frequency changes
    void updatePhaseIncrement() {
        phaseIncrement = 2.0f * M_PI_F * frequency / sampleRate;
    }
    static constexpr int32_t LUT_SIZE = 1024;
    void updateIndexIncrement() {
        lutIndexIncrement = static_cast<int32_t>(LUT_SIZE * frequency / sampleRate);
    }
    SamplePrecision processAudioSample() {
        // Use LUTs only if ESP_PLATFORM is defined
        if (false) {
                // Get normalized index (0.0 to 1.0)
                FloatType normalizedIndex = static_cast<FloatType>(lutIndex) / LUT_SIZE;
                // Get sine samples from LUTs
                SamplePrecision sine = sinLUT[lutIndex];
                // Get triangle samples from LUTs
                SamplePrecision triangle = triLUT[lutIndex];
                // Interpolate between sine and triangle based on waveshape
                return (SamplePrecision(1.0) - waveshape) * sine + waveshape * triangle;
            } else {
                // Calculate sine wave using phase directly
                SamplePrecision sine = std::sin(phase);
                // Calculate triangle wave using phase directly
                SamplePrecision triangle = SamplePrecision(2.0) * static_cast<SamplePrecision>(std::abs(phase / M_PI_F - 1.0) - 1.0);
                // Interpolate between sine and triangle based on waveshape
                return (SamplePrecision(1.0) - waveshape) * sine + waveshape * triangle;
            }
    }
};
#ifndef ESP_PLATFORM
    }}} // namespace VST3
#endif