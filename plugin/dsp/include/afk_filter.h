#pragma once

#include <cmath>
#include <algorithm>
#include "afk_types.h"

#ifdef ESP_PLATFORM
    #include "esp_system.h"
#else
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
#endif

/** Base filter class with common functionality */
template<class SamplePrecision>
class Filter {
public:
    Filter() {}
    virtual ~Filter() = default;
    FloatType sampleRate;
protected:
    //FloatType freq = 1000.0;
    //FloatType q = 0.707;
    /** Convert frequency in Hz to normalized frequency */
    SamplePrecision freqToNorm(FloatType freq) const {
        return freq / sampleRate;
    }
    /** Calculate pole position for resonant filter */
    SamplePrecision calcPole(FloatType freq, FloatType q) const {
        SamplePrecision normFreq = freqToNorm(freq);
        SamplePrecision w0 = 2 * M_PI * normFreq;
        return std::exp(-w0 / q);
    }
    virtual void updateCoefficients() {}
};

/** Lowpass Filter */
template<class SamplePrecision>
class LPF : public Filter<SamplePrecision> {
private:
    // Filter parameters
    FloatType sampleRate;
    FloatType frequency;
    FloatType q;
    // Filter state (delay line)
    SamplePrecision delayLine[3];
    // Cached coefficients
    SamplePrecision const0;
    bool coefficientsNeedUpdate;
    // Filter coefficients
    SamplePrecision a1, a2;  // feedback coefficients
    SamplePrecision b0, b1, b2;  // feedforward coefficients
    void updateCoefficients() {
        if (!coefficientsNeedUpdate) return;
        // Convert frequency to normalized angular frequency
        // omega = 2pi * f / sr
        SamplePrecision omega = const0 * std::max(SamplePrecision(0.0), SamplePrecision(frequency));
        SamplePrecision cosOmega = std::cos(FloatType(omega));
        SamplePrecision sinOmega = std::sin(FloatType(omega));
        // Calculate filter coefficients
        // alpha = 0.5 * (sin(omega) / q)
        SamplePrecision alpha = SamplePrecision(0.5) * (sinOmega / std::max(SamplePrecision(0.001), SamplePrecision(q)));
        // a0_inv = 1 / (1 + alpha)
        SamplePrecision a0_inv = SamplePrecision(1.0) / (SamplePrecision(1.0) + alpha);
        // Biquad coefficients for 2nd order Butterworth LPF
        b0 = (SamplePrecision(1.0) - cosOmega) * SamplePrecision(0.5) * a0_inv;
        b1 = (SamplePrecision(1.0) - cosOmega) * a0_inv;
        b2 = b0;
        a1 = SamplePrecision(-2.0) * cosOmega * a0_inv;
        a2 = (alpha - SamplePrecision(1.0)) * a0_inv;
        coefficientsNeedUpdate = false;
    }
public:
    LPF() : frequency(1000), q(1.0), sampleRate(48000), 
            delayLine{0.0, 0.0, 0.0}, coefficientsNeedUpdate(true) { setSampleRate(48000); }
    void setSampleRate(FloatType sr) {
        sampleRate = sr;
        // const0 = 2pi / sr
        const0 = 6.2831855 / std::min(FloatType(192000.0), std::max(FloatType(1.0), sampleRate));
        coefficientsNeedUpdate = true;
    }
    void setCutoff(FloatType freq) {
        frequency = freq;
        coefficientsNeedUpdate = true;
    }
    void setResonance(FloatType resonance) {
        q = resonance;
        coefficientsNeedUpdate = true;
    }
    // Getters for current parameter values
    FloatType getFrequency() const { return frequency; }
    FloatType getResonance() const { return q; }
    FloatType getSampleRate() const { return sampleRate; }
    void reset() {
        delayLine[0] = SamplePrecision(0.0);
        delayLine[1] = SamplePrecision(0.0);
        delayLine[2] = SamplePrecision(0.0);
    }
    SamplePrecision process(SamplePrecision input) {
        updateCoefficients();
        // Direct Form II biquad implementation
        delayLine[0] = input - a1 * delayLine[1] - a2 * delayLine[2];
        SamplePrecision output = b0 * delayLine[0] + b1 * delayLine[1] + b2 * delayLine[2];
        // Shift delay line
        delayLine[2] = delayLine[1];
        delayLine[1] = delayLine[0];
        return output;
    }
    void process(SamplePrecision* input, SamplePrecision* output, int numSamples) {
        updateCoefficients();
        
        for (int i = 0; i < numSamples; ++i) {
            delayLine[0] = input[i] - a1 * delayLine[1] - a2 * delayLine[2];
            output[i] = b0 * delayLine[0] + b1 * delayLine[1] + b2 * delayLine[2];
            delayLine[2] = delayLine[1];
            delayLine[1] = delayLine[0];
        }
    }
};

/** Highpass Filter */
template<class SamplePrecision>
class HPF : public Filter<SamplePrecision> {
private:
    // Filter parameters
    FloatType sampleRate;
    FloatType frequency;
    FloatType q;
    // Filter state (delay line)
    SamplePrecision delayLine[3];
    // Cached coefficients
    SamplePrecision const0;
    bool coefficientsNeedUpdate;
    // Filter coefficients
    SamplePrecision a1, a2;  // feedback coefficients
    SamplePrecision b0, b1, b2;  // feedforward coefficients
    void updateCoefficients() {
        if (!coefficientsNeedUpdate) return;
        // Convert frequency to normalized angular frequency
        SamplePrecision omega = const0 * std::max(SamplePrecision(0.0), SamplePrecision(frequency));
        SamplePrecision cosOmega = std::cos(FloatType(omega));
        SamplePrecision sinOmega = std::sin(FloatType(omega));
        // Calculate filter coefficients
        SamplePrecision alpha = SamplePrecision(0.5) * (sinOmega / std::max(SamplePrecision(0.001), SamplePrecision(q)));
        SamplePrecision a0_inv = SamplePrecision(1.0) / (SamplePrecision(1.0) + alpha);
        // Biquad coefficients for 2nd order Butterworth HPF
        b0 = (SamplePrecision(1.0) + cosOmega) * SamplePrecision(0.5) * a0_inv;
        b1 = (SamplePrecision(-1.0) - cosOmega) * a0_inv;
        b2 = b0;
        a1 = SamplePrecision(-2.0) * cosOmega * a0_inv;
        a2 = (alpha - SamplePrecision(1.0)) * a0_inv;
        coefficientsNeedUpdate = false;
    }

public:
    HPF() : frequency(1000), q(1.0), sampleRate(44100), 
            delayLine{0.0, 0.0, 0.0}, coefficientsNeedUpdate(true) {
        setSampleRate(44100);
    }
    void setSampleRate(FloatType sr) {
        sampleRate = sr;
        const0 = 6.2831855f / std::min(FloatType(192000.0), std::max(FloatType(1.0), sampleRate));
        coefficientsNeedUpdate = true;
    }
    void setCutoff(FloatType freq) {
        frequency = freq;
        coefficientsNeedUpdate = true;
    }
    void setResonance(FloatType resonance) {
        q = resonance;
        coefficientsNeedUpdate = true;
    }
    // Getters for current parameter values
    FloatType getFrequency() const { return frequency; }
    FloatType getResonance() const { return q; }
    FloatType getSampleRate() const { return sampleRate; }
    void reset() {
        delayLine[0] = 0.0;
        delayLine[1] = 0.0;
        delayLine[2] = 0.0;
    }
    SamplePrecision process(SamplePrecision input) {
        updateCoefficients();
        // Direct Form II biquad implementation
        delayLine[0] = input - a1 * delayLine[1] - a2 * delayLine[2];
        SamplePrecision output = b0 * delayLine[0] + b1 * delayLine[1] + b2 * delayLine[2];
        // Shift delay line
        delayLine[2] = delayLine[1];
        delayLine[1] = delayLine[0];
        return output;
    }
    void process(SamplePrecision* input, SamplePrecision* output, int numSamples) {
        updateCoefficients();
        for (int i = 0; i < numSamples; ++i) {
            delayLine[0] = input[i] - a1 * delayLine[1] - a2 * delayLine[2];
            output[i] = b0 * delayLine[0] + b1 * delayLine[1] + b2 * delayLine[2];
            delayLine[2] = delayLine[1];
            delayLine[1] = delayLine[0];
        }
    }
};

/** Bandpass Filter */
template<class SamplePrecision>
class BPF {
private:
    // Filter parameters
    FloatType sampleRate;
    FloatType frequency;
    FloatType q;
    // Filter state (delay line)
    SamplePrecision delayLine[3];
    // Cached coefficients
    SamplePrecision const0;
    bool coefficientsNeedUpdate;
    // Filter coefficients
    SamplePrecision a1, a2;  // feedback coefficients
    SamplePrecision b0, b1, b2;  // feedforward coefficients
    void updateCoefficients() {
        if (!coefficientsNeedUpdate) return;
        // Convert frequency to normalized angular frequency
        SamplePrecision omega = const0 * std::max(SamplePrecision(0.0), frequency);
        SamplePrecision cosOmega = std::cos(omega);
        SamplePrecision sinOmega = std::sin(omega);
        // Calculate filter coefficients
        SamplePrecision alpha = SamplePrecision(0.5) * (sinOmega / std::max(SamplePrecision(0.001), q));
        SamplePrecision a0_inv = SamplePrecision(1.0) / (SamplePrecision(1.0) + alpha);
        // Biquad coefficients for 2nd order Band-Pass Filter
        b0 = alpha * a0_inv; // unchanged
        b1 = SamplePrecision(0.0); // unchanged
        b2 = -alpha * a0_inv; // unchanged
        a1 = SamplePrecision(-2.0) * cosOmega * a0_inv;
        a2 = (alpha - SamplePrecision(1.0)) * a0_inv;
        coefficientsNeedUpdate = false;
    }

public:
    BPF() : frequency(1000.0), q(1.0), sampleRate(44100), 
            delayLine{0.0, 0.0, 0.0}, coefficientsNeedUpdate(true) {
        setSampleRate(44100);
    }
    void setSampleRate(SamplePrecision sr) {
        sampleRate = sr;
        const0 = SamplePrecision(6.2831855) / std::min(SamplePrecision(192000.0),
                                 std::max(SamplePrecision(1.0), SamplePrecision(sampleRate)));
        coefficientsNeedUpdate = true;
    }
    void setCutoff(FloatType freq) {
        frequency = freq;
        coefficientsNeedUpdate = true;
    }
    void setResonance(FloatType resonance) {
        q = resonance;
        coefficientsNeedUpdate = true;
    }
    // Getters for current parameter values
    FloatType getFrequency() const { return frequency; }
    FloatType getResonance() const { return q; }
    FloatType getSampleRate() const { return sampleRate; }
    // Additional getters for band-pass specific information
    FloatType getBandwidth() const { return frequency / q; }
    FloatType getLowerCutoff() const { 
        FloatType bw = getBandwidth();
        return frequency - bw * 0.5; 
    }
    FloatType getUpperCutoff() const { 
        FloatType bw = getBandwidth();
        return frequency + bw * 0.5; 
    }
    void reset() {
        delayLine[0] = 0.0;
        delayLine[1] = 0.0;
        delayLine[2] = 0.0;
    }
    SamplePrecision process(SamplePrecision input) {
        updateCoefficients();
        // Direct Form II biquad implementation
        delayLine[0] = input - a1 * delayLine[1] - a2 * delayLine[2];
        SamplePrecision output = b0 * delayLine[0] + b1 * delayLine[1] + b2 * delayLine[2];
        // Shift delay line
        delayLine[2] = delayLine[1];
        delayLine[1] = delayLine[0];
        return output;
    }
    void process(SamplePrecision* input, SamplePrecision* output, int numSamples) {
        updateCoefficients();
        for (int i = 0; i < numSamples; ++i) {
            delayLine[0] = input[i] - a1 * delayLine[1] - a2 * delayLine[2];
            output[i] = b0 * delayLine[0] + b1 * delayLine[1] + b2 * delayLine[2];
            delayLine[2] = delayLine[1];
            delayLine[1] = delayLine[0];
        }
    }     
};

/** Median Filter */
template<class SamplePrecision>
class MF : public Filter<SamplePrecision> {
public:
    MF(int size = 5) : 
        windowSize(size),
        buffer(new SamplePrecision[size]),
        writePos(0) {
        reset();
    }
    ~MF() {
        delete[] buffer;
    }
    void setWindowSize(int size) {
        if (size > 0 && size != windowSize) {
            delete[] buffer;
            windowSize = size;
            buffer = new SamplePrecision[windowSize];
            reset();
        }
    }
    void setCutoff(FloatType cutoffHz) {
        // Rough approximation: median filter acts like LPF
        // Window size inversely related to cutoff frequency
        FloatType normalizedCutoff = cutoffHz / (this->sampleRate * 0.5f);
        int newSize = static_cast<int>(1.0f / (normalizedCutoff * 10.0f));
        newSize = std::max(3, std::min(101, newSize));
        // Ensure odd number
        if (newSize % 2 == 0) newSize++;
        setWindowSize(newSize);
    }
    void reset() {
        writePos = 0;
        std::fill(buffer, buffer + windowSize, 0.0);
    }
    SamplePrecision process(SamplePrecision input) {
        buffer[writePos] = input;
        writePos = (writePos + 1) % windowSize;
        // Create a copy of the buffer and sort it
        SamplePrecision sorted[windowSize];
        for (int i = 0; i < windowSize; i++) {
            sorted[i] = buffer[(writePos + windowSize - i - 1) % windowSize];
        }
        std::sort(sorted, sorted + windowSize);
        return sorted[windowSize / 2];
    }
private:
    int windowSize;
    SamplePrecision* buffer;
    int writePos;
};
#ifndef ESP_PLATFORM
    }}} // namespace VST3
#endif