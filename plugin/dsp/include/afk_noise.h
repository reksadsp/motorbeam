#pragma once

#include <cmath>
#include <ctime>
#include <cstdint>
#include <cstdlib>
#include "afk_types.h"

#ifdef ESP_PLATFORM
    #include "esp_system.h"
    #include "esp_random.h"
#else
	#include "pluginterfaces/base/ftypes.h"
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
#endif

// Global initialization to seed once
namespace {
    struct RandomInitializer {
        RandomInitializer() {
            #ifdef ESP_PLATFORM
                srand(esp_random());
            #else
                srand(time(nullptr));
            #endif
        }
    };
    static RandomInitializer g_randomInit;
    
    // Simple counter for unique seeds
    static uint32_t g_instanceCounter = 0;
}
//==============================================================================
/** Base noise class with common functionality */
template <class SamplePrecision>
class Noise
{
public:
    Noise() {
        // Each instance gets a unique seed based on global counter and time
        rngState = time(nullptr) + (++g_instanceCounter) * 1103515245U;
    }
    virtual ~Noise() {}
protected:
    // Simple LCG random number generator
    SamplePrecision nextRandom() {
        rngState = rngState * 1664525U + 1013904223U;
        return SamplePrecision(static_cast<int>(rngState));
    }
    // Get normalized random value in [-1.0, 1.0]
    SamplePrecision getRandomSample() {
        const SamplePrecision one = SamplePrecision(1.0f);
        const SamplePrecision two = SamplePrecision(2.0f);
        const SamplePrecision invMax = one / SamplePrecision(4294967296.0f); // 2^32
        SamplePrecision raw = nextRandom() * invMax;
        return raw * two - one;
    }
private:
    uint32_t rngState;
};
//==============================================================================
/** White Noise Generator */
template <class SamplePrecision>
class WhiteNoise : public Noise<SamplePrecision>
{
public:
    WhiteNoise() : Noise<SamplePrecision>() {}
    // Generate a single sample
    SamplePrecision getSample() {
        return this->getRandomSample();
    }
    // Fill an external buffer with white noise samples
    void fillBuffer(SamplePrecision* buffer, int32_t size) {
        for (int32_t frame = 0; frame < size; frame++) {
            buffer[frame] = this->getRandomSample();
        }
    }
};
//==============================================================================
/** Pink Noise Generator */
template<class SamplePrecision>
class PinkNoise : public Noise<SamplePrecision>
{
public:
    PinkNoise() : Noise<SamplePrecision>(), b0(0), b1(0), b2(0) {}
    // Generate a single sample
    SamplePrecision getSample() {
        const SamplePrecision one = SamplePrecision(1.0f);
        const SamplePrecision two = SamplePrecision(2.0f);
        // Pink filter coefficients in fixed-point
        const SamplePrecision coeff_b0 = SamplePrecision(0.99765f);
        const SamplePrecision coeff_b1 = SamplePrecision(0.96300f);
        const SamplePrecision coeff_b2 = SamplePrecision(0.57000f);
        const SamplePrecision gain_b0 = SamplePrecision(0.0990460f);
        const SamplePrecision gain_b1 = SamplePrecision(0.2965164f);
        const SamplePrecision gain_b2 = SamplePrecision(1.0526913f);
        const SamplePrecision gain_direct = SamplePrecision(0.1848f);
        // Get white noise from base class
        SamplePrecision accu = this->getRandomSample();
        // IIR filter taps (fixed-point ops)
        b0 = coeff_b0 * b0 + gain_b0 * accu;
        b1 = coeff_b1 * b1 + gain_b1 * accu;
        b2 = coeff_b2 * b2 + gain_b2 * accu;
        return b0 + b1 + b2 + accu * gain_direct;
    }

    // Fill an external buffer with pink noise samples
    void fillBuffer(SamplePrecision* buffer, int32_t size) {
        const SamplePrecision one = SamplePrecision(1.0f);
        const SamplePrecision two = SamplePrecision(2.0f);
        // Pink filter coefficients in fixed-point
        const SamplePrecision coeff_b0 = SamplePrecision(0.99765f);
        const SamplePrecision coeff_b1 = SamplePrecision(0.96300f);
        const SamplePrecision coeff_b2 = SamplePrecision(0.57000f);
        const SamplePrecision gain_b0 = SamplePrecision(0.0990460f);
        const SamplePrecision gain_b1 = SamplePrecision(0.2965164f);
        const SamplePrecision gain_b2 = SamplePrecision(1.0526913f);
        const SamplePrecision gain_direct = SamplePrecision(0.1848f);
        for (int32_t frame = 0; frame < size; ++frame) {
            // Get white noise from base class
            SamplePrecision accu = this->getRandomSample();
            // IIR filter taps (fixed-point ops)
            b0 = coeff_b0 * b0 + gain_b0 * accu;
            b1 = coeff_b1 * b1 + gain_b1 * accu;
            b2 = coeff_b2 * b2 + gain_b2 * accu;
            SamplePrecision sample = b0 + b1 + b2 + accu * gain_direct;
            buffer[frame] = sample;
        }
    }
    // Reset filter state
    void reset() {
        b0 = b1 = b2 = SamplePrecision(0);
    }
private:
    SamplePrecision b0, b1, b2;
};
//==============================================================================
/** Brown Noise Generator */
template<class SamplePrecision>
class BrownNoise : public Noise<SamplePrecision>
{
public:
BrownNoise() : Noise<SamplePrecision>(), sample(SamplePrecision(0.0)), accu(SamplePrecision(0.0)) {}
    BrownNoise(FloatType sampleRate) : Noise<SamplePrecision>(), sample(SamplePrecision(0.0)), accu(SamplePrecision(0.0)) 
    {
        // Precompute scaling factor
        setSampleRate(sampleRate);
    }
    // Generate a single sample
    SamplePrecision getSample() {
        const SamplePrecision f = SamplePrecision(0.0045f);
        const SamplePrecision one = SamplePrecision(1.0f);

        // accu = f * sample + (1 - f) * accu
        accu = f * sample + (one - f) * accu;
        // sample = scaling * accu
        sample = scaling * accu;
        return sample;
    }
    // Fill an external buffer with brown noise samples
    void fillBuffer(SamplePrecision* buffer, int32_t size) {
        const SamplePrecision f = SamplePrecision(0.0045f);
        const SamplePrecision one = SamplePrecision(1.0f);

        for (int32_t frame = 0; frame < size; ++frame) {
            // accu = f * sample + (1 - f) * accu
            accu = f * sample + (one - f) * accu;
            // sample = scaling * accu
            sample = scaling * accu;
            buffer[frame] = sample;
        }
    }
    void setSampleRate(FloatType sr) {
        FloatType scaleFactor = 1.55f * 100.0f / std::sqrt(std::sqrt(sr));
        scaling = SamplePrecision(scaleFactor);
    }
    // Reset generator state
    void reset() {
        scaling = sample = accu = SamplePrecision(0);
    }
private:
    SamplePrecision scaling, sample, accu;
};
#ifndef ESP_PLATFORM
    }}} // namespace VST3
#endif