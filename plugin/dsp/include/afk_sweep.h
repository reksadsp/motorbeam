#pragma once

#include <cmath>
#include <algorithm>

#ifdef ESP_PLATFORM
    #include "esp_system.h"
#else
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
#endif

/** Base sweep generator class */
template<class SamplePrecision>
class Sweep {
public:
    enum class Shape {
        Linear,
        Exponential,
        Logarithmic,
        Sinusoidal,
        Sigmoid
    };

    Sweep() : 
        sampleRate(48000.0),
        duration(1.0),
        startFreq(100.0),
        endFreq(1000.0),
        shape(Shape::Linear),
        time(0.0),
        isActive(false) {}

    virtual ~Sweep() = default;

    /** Set sample rate */
    void setSampleRate(double sr) { 
        sampleRate = sr; 
        updateDurationSamples(); 
    }

    /** Get sample rate */
    double getSampleRate() const { return sampleRate; }

    /** Set duration in seconds */
    void setDuration(double dur) { 
        duration = dur; 
        updateDurationSamples(); 
    }

    /** Set start frequency */
    void setStartFreq(double freq) { startFreq = freq; }

    /** Set end frequency */
    void setEndFreq(double freq) { endFreq = freq; }

    /** Set sweep shape */
    void setShape(Shape shape) { this->shape = shape; }

    /** Start the sweep */
    void setGate(bool gate) {
        time = 0.0;
        isActive = gate;
    }
    
    void setActive(bool active) { isActive = active; }
    bool getIsActive() const { return isActive; }

    /** Reset the sweep */
    void reset() {
        time = 0.0;
        isActive = false;
    }

    /** Process one sample */
    SamplePrecision process() {
        if (!isActive) return 0.0;

        // Calculate normalized time (0 to 1)
        double normTime = time / durationSamples;

        // Calculate frequency based on shape
        double freq = 0.0;
        switch (shape) {
            case Shape::Linear:
                freq = startFreq + normTime * (endFreq - startFreq);
                break;
            
            case Shape::Exponential:
                freq = startFreq * std::pow(endFreq / startFreq, normTime);
                break;
            
            case Shape::Logarithmic:
                freq = startFreq * std::exp(normTime * std::log(endFreq / startFreq));
                break;
            
            case Shape::Sinusoidal:
                freq = startFreq + (endFreq - startFreq) * (1.0 + std::sin(M_PI * normTime)) / 2.0;
                break;
            
            case Shape::Sigmoid:
                freq = startFreq + (endFreq - startFreq) / (1.0 + std::exp(-10.0 * (normTime - 0.5)));
                break;
        }

        // Update time
        time += 1.0;
        if (time >= durationSamples) {
            reset();
        }

        return static_cast<SamplePrecision>(freq);
    }

private:
    double sampleRate;
    double duration;
    double durationSamples;
    double startFreq;
    double endFreq;
    Shape shape;
    double time;
    bool isActive;

    void updateDurationSamples() {
        durationSamples = duration * sampleRate;
    }
};

/** Specialized sweep for frequency modulation */
template<class SamplePrecision>
class FrequencySweep : public Sweep<SamplePrecision> {
public:
    FrequencySweep() : Sweep<SamplePrecision>() {}

    /** Set frequency range */
    void setFrequencyRange(double minFreq, double maxFreq) {
        this->setStartFreq(minFreq);
        this->setEndFreq(maxFreq);
    }

    /** Get current frequency */
    SamplePrecision getCurrentFrequency() {
        return this->process();
    }
};
#ifndef ESP_PLATFORM
    }}} // namespaces 
#endif