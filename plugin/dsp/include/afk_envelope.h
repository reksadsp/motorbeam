#pragma once

#include <cmath>
#include <vector>
#include <algorithm>
#include "afk_types.h"

#ifdef ESP_PLATFORM
    #include "esp_system.h"
#else
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
#endif

//==============================================================================
/** Base envelope class with common functionality */
template<class SamplePrecision>
class Envelope 
{
public:
    Envelope() : sampleRate(48000.0), isActive(false) {}
    virtual ~Envelope() = default;
    /** Set the sample rate */
    void setSampleRate(FloatType sr) { sampleRate = sr; }
    /** Check if envelope is active */
    bool getIsActive() const { return isActive; }
    /** Process one sample */
    virtual SamplePrecision processAudioSample(SamplePrecision sample) = 0;
    /** Reset envelope to initial state */
    virtual void reset() = 0;
protected:
    FloatType sampleRate;
    bool isActive;
    uint64_t timeCounter;
    /** Convert time in seconds to samples */
    uint64_t timeToSamples(FloatType timeSeconds) const {
        return static_cast<uint64_t>(std::max(FloatType(1.0), timeSeconds * sampleRate));
    }
    /** Clamp value between min and max */
    FloatType clamp(FloatType value, FloatType min, FloatType max) const {
        return std::max(min, std::min(max, value));
    }
};
//==============================================================================
/** Decay Envelope Generator */
template<class SamplePrecision>
class D : public Envelope<SamplePrecision>
{
private:
    FloatType decayTime;
    uint64_t decayTimeSamples;
    bool Gate, previousGate;
    SamplePrecision decayCoeff;  
    // Exponential decay coefficient
    void calculateCoefficients() {
        decayTimeSamples = this->timeToSamples(decayTime);
        // Calculate exponential decay coefficient
        // We want to reach a much smaller value (0.01) of initial value after decayTime
        // Formula: coeff = exp(ln(0.01) / decaySamples)
        if (decayTimeSamples > 0) {
            decayCoeff = std::exp(std::log(FloatType(0.01)) / (FloatType(decayTimeSamples) + FloatType(2.0)));  // Add 2 samples margin
        } else {
            decayCoeff = FloatType(0.0);
        }
    }
public:
    D() : decayTime(0.1), decayTimeSamples(0),
          Gate(false), previousGate(false),
          decayCoeff(0.0) {
          calculateCoefficients();
    }
    SamplePrecision processAudioSample(SamplePrecision sample) {
        // Decay phase 
        if (this->timeCounter < decayTimeSamples) {
            this->timeCounter++;
        } else {
            // Stop when we reached the end of the decay time
            sample = SamplePrecision(0.0);
            this->Gate = false;
            this->isActive = false;
        }
        previousGate = Gate;
        if (this->isActive)
            // Exponential decay: multiply by coefficient each sample
            return sample*decayCoeff;
        else
            return SamplePrecision(0.0);
    }
    void reset() override {
        Gate = false;
        previousGate = false;
        this->isActive = false;
        this->timeCounter = 0;
    }
    // Trigger the envelope (gate on/off)
    void setGate(bool gateState) {
        previousGate = Gate;
        Gate = gateState;
        // Update previous gate state for next cycle
        bool triggerDetected = Gate && !previousGate;
        // Trigger: activate decay
        if (triggerDetected) {
            this->isActive = true;
            this->timeCounter = 0;
        }
    }
    // Set decay time in seconds
    void setDecayTime(FloatType timeSeconds) {
        decayTime = timeSeconds;
        calculateCoefficients();
    }
    // Get decay time in seconds
    FloatType getDecayTime() const {
        return decayTime;
    } 
};
//==============================================================================
/** Decay Release Envelope Generator */
template<class SamplePrecision>
class DR : public Envelope<SamplePrecision>
{
private:
    FloatType decayTime, releaseTime;
    uint32_t decayTimeSamples, releaseTimeSamples;
    bool Gate, previousGate;
    SamplePrecision decayCoeff, releaseCoeff;  // Exponential decay coefficient
    enum State { Decay, Release };
    State state;
    void calculateCoefficients() {
        decayTimeSamples = this->timeToSamples(decayTime);
        releaseTimeSamples = this->timeToSamples(releaseTime);
        // Calculate exponential decay coefficient
        // We want to reach ~1% (0.01) of initial value after decayTime
        // Formula: coeff = exp(ln(0.01) / decaySamples)
        if (decayTimeSamples > 0) {
            decayCoeff = std::exp(std::log(FloatType(0.01)) / (FloatType(decayTimeSamples) + FloatType(2.0)));  // Add 2 samples margin
        } else {
            decayCoeff = FloatType(0.0);
        }
        // Calculate linear release coefficient
        if (releaseTimeSamples > 0) {
            releaseCoeff = (FloatType(0.99) / FloatType(releaseTimeSamples) + FloatType(2.0));  // Add 2 samples margin
        } else {
            releaseCoeff = FloatType(0.0);
        }
    }
public:
    DR() : decayTime(0.1), releaseTime(0.1), 
           decayTimeSamples(0), releaseTimeSamples(0),
           Gate(false), previousGate(false),
           decayCoeff(0.0), releaseCoeff(0.0),
           state(State::Decay) {
           calculateCoefficients();
    }
    SamplePrecision processAudioSample(SamplePrecision sample) { 
        SamplePrecision output = sample;
        SamplePrecision currentLevel = 1.0;
        switch(state) {
            case State::Decay: 
                // Decay phase 
                if (this->timeCounter < decayTimeSamples) {
                    // Exponential decay: multiply by coefficient each sample
                    output *= decayCoeff;
                    this->timeCounter++;
                } else {
                    // Release when we reached the end of the decay time
                    state = State::Release;
                }
                break;
            case State::Release:
                // Release phase
                if (this->timeCounter < decayTimeSamples + releaseTimeSamples) {
                    // Linear release: substract coefficient each sample
                    output -= releaseCoeff;
                    this->timeCounter++;
                    } else {
                    // Stop when we reached the end of the release time
                    output = SamplePrecision(0.0);
                    this->Gate = false;
                    this->isActive = false;
                }
                break;
        }
        previousGate = Gate;
        if (this->isActive)
            return output;
        else
            return SamplePrecision(0.0); 
    }
    void reset() override {
        Gate = false;
        previousGate = false;
        this->isActive = false;
        this->timeCounter = 0;
    }
    // Trigger the envelope (gate on/off)
    void setGate(bool gateState) {
        previousGate = Gate;
        Gate = gateState;
        // Update previous gate state for next cycle
        bool triggerDetected = Gate && !previousGate;
        // Rising Gate edge detector: activate Decay
        if (triggerDetected) {
            this->isActive = true;
            this->timeCounter = 0;
            state = State::Decay;
        }
        // Falling Gate edge detector: activate Release 
        if (!triggerDetected) {
            this->isActive = true;
            state = State::Release;
        }
    }
    // Set decay time in seconds
    void setDecayTime(FloatType timeSeconds) {
        decayTime = timeSeconds;
        calculateCoefficients();
    }
    // Get decay time in seconds
    FloatType getDecayTime() const {
        return decayTime;
    }
    // Set release time in seconds
    void setReleaseTime(FloatType timeSeconds) {
        releaseTime = timeSeconds;
        calculateCoefficients();
    }
    // Get release time in seconds
    FloatType getReleaseTime() const {
        return releaseTime;
    }     
};
//==============================================================================
/** Attack/Release Envelope Generator */
template<class SamplePrecision>
class AR : public Envelope<SamplePrecision> 
{
private:
    FloatType attackTime, releaseTime;
    uint64_t attackTimeSamples, releaseTimeSamples;
    bool Gate, previousGate;
    SamplePrecision currentLevel, attackCoeff, releaseCoeff;  // Linear attack and release coefficients
    enum State { Attack, Release };
    State state;
    void calculateCoefficients() {
        attackTimeSamples = this->timeToSamples(attackTime);
        releaseTimeSamples = this->timeToSamples(releaseTime);
        attackCoeff = (1.0 / static_cast<FloatType>(attackTimeSamples));
        releaseCoeff = (FloatType(0.99) / FloatType(releaseTimeSamples));  // Add 2 samples margin
    }
public:
    AR() : attackTime(0.01), releaseTime(0.1),
           attackTimeSamples(0), releaseTimeSamples(0),
           Gate(false), previousGate(false), currentLevel(0.7),
           attackCoeff(0.0), releaseCoeff(0.0),
           state(State::Attack) {
        calculateCoefficients();
    }
    SamplePrecision processAudioSample(SamplePrecision sample) {
        SamplePrecision output = sample;
        SamplePrecision currentLevel = 1.0;
        switch (state) {
            case State::Attack:
                // Attack curve
                if (this->timeCounter < attackTimeSamples) {
                    // Linear attack: multiply by coefficient each sample
                    currentLevel = (this->timeCounter * attackCoeff);
                    output *= currentLevel;
                    this->timeCounter++;
                } else {
                    state = State::Release;
                }
                break;
            case State::Release:
                // Release phase
                if (this->timeCounter < releaseTimeSamples) {
                    // Linear release: substract coefficient each sample
                    currentLevel -= (this->timeCounter * releaseCoeff);
                    if (currentLevel < 0.0) currentLevel = 0.0; // Clamp to 0
                    output *= currentLevel;
                    this->timeCounter++;
                } else {
                    // Stop when we reached the end of the release time
                    output = SamplePrecision(0.0);
                    this->Gate = false;
                    this->isActive = false;
                }
                break;
        }
        if (this->isActive)
            return output;
        else
            return SamplePrecision(0.0);
    }
    void reset() override {
        Gate = false;
        previousGate = false;
        this->timeCounter = 0;
        this->isActive = false;
        state = State::Attack;
    }
    // Trigger the envelope (gate on/off) 
    void setGate(bool gateState) {
        previousGate = Gate;
        Gate = gateState;
        // Update previous gate state for next cycle
        bool triggerDetected = Gate && !previousGate;
        // Rising Gate edge detector: activate Attack
        if (triggerDetected) {
            // Attack triggered - start from current value
            this->isActive = true;
            this->timeCounter = 0;
            state = State::Attack;
        }
        // Falling Gate edge detector: activate Release
        if (!triggerDetected) {
            // Release triggered - start from current value
            this->isActive = true;
            state = State::Release;
        }
    }
    // Set attack time in seconds 
    void setAttackTime(double timeSeconds) {
        attackTime = timeSeconds;
        calculateCoefficients();
    }
    // Set release time in seconds 
    void setReleaseTime(double timeSeconds) {
        releaseTime = timeSeconds;
        calculateCoefficients();
    }
    // Get attack time in seconds 
    double getAttackTime() const {
        return attackTime;
    }
    // Get release time in seconds 
    double getReleaseTime() const {
        return releaseTime;
    }
};
//==============================================================================
// Attack/Sustain/Release Envelope Generator 
template<class SamplePrecision>
class ASR : public Envelope<SamplePrecision> 
{
private:
    FloatType attackTime, sustainLevel, releaseTime;
    uint64_t attackTimeSamples, releaseTimeSamples;
    bool Gate, previousGate;
    SamplePrecision currentLevel, attackCoeff, releaseCoeff;  // Linear attack and release coefficients
    enum State { Attack, Sustain, Release };
    State state;
    void calculateCoefficients() {
        attackTimeSamples = this->timeToSamples(attackTime);
        releaseTimeSamples = this->timeToSamples(releaseTime);
        attackCoeff = (FloatType(1.0)/ static_cast<FloatType>(attackTimeSamples));
        releaseCoeff = (FloatType(1.0)/ static_cast<FloatType>(releaseTimeSamples));  // Add 2 samples margin
    }
public:
    ASR() : attackTime(0.01), sustainLevel(0.7), releaseTime(0.1),
           attackTimeSamples(0), releaseTimeSamples(0),
           Gate(false), previousGate(false), currentLevel(0.7),
           attackCoeff(0.0), releaseCoeff(0.0),
           state(State::Attack) {
        calculateCoefficients();
    }
    SamplePrecision processAudioSample(SamplePrecision sample) {
        SamplePrecision output = sample;
        switch (state) {
            case State::Attack:
                // Attack curve
                if (this->timeCounter < attackTimeSamples) {
                    // Linear attack: multiply by coefficient each sample
                    currentLevel = (this->timeCounter * attackCoeff);
                    output *= currentLevel;
                    this->timeCounter++;
                } else {
                    state = State::Sustain;
                }
                break;
            case State::Sustain:
                currentLevel = sustainLevel;
                output *= currentLevel;
                break;
            case State::Release:
                // Release phase
                if (this->timeCounter < releaseTimeSamples) {
                    // Linear release: substract coefficient each sample
                    currentLevel -= (this->timeCounter * releaseCoeff);
                    if (currentLevel < 0.0) currentLevel = 0.0; // Clamp to 0
                    output *= currentLevel;
                    this->timeCounter++;
                } else {
                    // Stop when we reached the end of the release time
                    output = SamplePrecision(0.0);
                    this->Gate = false;
                    this->isActive = false;
                }
                break;
        }
        if (this->isActive)
            return output;
        else
            return SamplePrecision(0.0);
    }
    void reset() override {
        Gate = false;
        previousGate = false;
        this->timeCounter = 0;
        this->isActive = false;
        state = State::Attack;
    }
    // Trigger the envelope (gate on/off) 
    void setGate(bool gateState) {
        previousGate = Gate;
        Gate = gateState;
        // Update previous gate state for next cycle
        bool triggerDetected = Gate && !previousGate;
        // Rising Gate edge detector: activate Attack
        if (triggerDetected) {
            // Attack triggered - start from current value
            this->isActive = true;
            this->timeCounter = 1;
            state = State::Attack;
        }
        // Falling Gate edge detector: activate Release
        if (!triggerDetected) {
            // Release triggered - start from current value
            this->isActive = true;
            this->timeCounter = 1;
            state = State::Release;
        }
    }
    void setAttackTime(double timeSeconds) {
        attackTime = timeSeconds;
        calculateCoefficients();
    }
    void setSustainLevel(double level) {
        sustainLevel = this->clamp(level, 0.0, 1.0);
        calculateCoefficients();
    }
    void setReleaseTime(double timeSeconds) {
        releaseTime = timeSeconds;
        calculateCoefficients();
    }
    double getAttackTime() const {
        return attackTime;
    }
    double getSustainLevel() const {
        return sustainLevel;
    }
    double getReleaseTime() const {
        return releaseTime;
    }
};
//==============================================================================
// Attack/Decay/Sustain/Release Envelope Generator 
template<class SamplePrecision>
class ADSR : public Envelope<SamplePrecision> 
{
private:
    FloatType attackTime, decayTime, sustainLevel, releaseTime;
    uint64_t attackTimeSamples, decayTimeSamples, releaseTimeSamples;
    bool Gate, previousGate;
    SamplePrecision currentLevel, attackCoeff, decayCoeff, releaseCoeff;  // Linear attack and release coefficients
    enum State { Attack, Decay, Sustain, Release };
    State state;
    void calculateCoefficients() {
        attackTimeSamples = this->timeToSamples(attackTime);
        decayTimeSamples = this->timeToSamples(decayTime);
        releaseTimeSamples = this->timeToSamples(releaseTime);
        currentLevel = sustainLevel;
        attackCoeff = (FloatType(1.0)/ static_cast<FloatType>(attackTimeSamples));
        decayCoeff = std::exp(std::log(FloatType(sustainLevel)) / (FloatType(decayTimeSamples)));
        releaseCoeff = (FloatType(sustainLevel) / static_cast<FloatType>(releaseTimeSamples));
    }
public:
    ADSR() : attackTime(0.01), decayTime(0.1), sustainLevel(0.7), releaseTime(0.1),
           attackTimeSamples(0), decayTimeSamples(0), releaseTimeSamples(0),
           Gate(false), previousGate(false), currentLevel(0.7),
           attackCoeff(0.0), decayCoeff(0.0), releaseCoeff(0.0),
           state(State::Attack) {
        calculateCoefficients();
    }
    SamplePrecision processAudioSample(SamplePrecision sample) {
        SamplePrecision output = sample;
        switch (state) {
            case State::Attack:
                // Attack curve
                if (this->timeCounter < attackTimeSamples) {
                    // Linear attack: 
                    currentLevel = (this->timeCounter * attackCoeff);
                    this->timeCounter++;
                } else {
                    this->timeCounter = 1;
                    state = State::Decay;
                }
                break;
            case State::Decay: 
                // Decay phase 
                if (this->timeCounter < decayTimeSamples) {
                    // Exponential decay: 
                    currentLevel *= decayCoeff;
                    this->timeCounter++;
                } else {
                    // Release when we reached the end of the decay time
                    this->timeCounter = 1;
                    state = State::Sustain;
                }
                break;
            case State::Sustain:
                // Sustain phase
                if (sustainLevel == 0.0) {
                    state = State::Release;
                }
                currentLevel = sustainLevel;
                break;
            case State::Release:
                // Release phase
                if (this->timeCounter < releaseTimeSamples) {
                    // Linear release: 
                    currentLevel = (releaseTimeSamples - this->timeCounter) * releaseCoeff;
                    this->timeCounter++;
                } else {
                    // Stop when we reached the end of the release time
                    output = SamplePrecision(0.0);
                    this->Gate = false;
                    this->isActive = false;
                }
                break;
        }
        output *= currentLevel;
        if (this->isActive)
            return output;
        else
            return SamplePrecision(0.0);
    }
    void reset() override {
        Gate = false;
        previousGate = false;
        this->timeCounter = 0;
        this->isActive = false;
        state = State::Attack;
    }
    // Trigger the envelope (gate on/off) 
    void setGate(bool gateState) {
        previousGate = Gate;
        Gate = gateState;
        // Update previous gate state for next cycle
        bool triggerDetected = Gate && !previousGate;
        // Rising Gate edge detector: activate Attack
        if (triggerDetected) {
            // Attack triggered - start from current value
            this->isActive = true;
            this->timeCounter = 1;
            state = State::Attack;
        }
        // Falling Gate edge detector: activate Release
        if (!triggerDetected) {
            // Release triggered - start from current value
            state = State::Release;
        }
    }
    void setAttackTime(double timeSeconds) {
        attackTime = timeSeconds;
        calculateCoefficients();
    }
    FloatType getAttackTime() const {
        return attackTime;
    }
    void setDecayTime(double timeSeconds) {
        decayTime = timeSeconds;
        calculateCoefficients();
    }
    FloatType getDecayTime() const {
        return decayTime;
    }
    void setSustainLevel(double level) {
        sustainLevel = this->clamp(level, 0.0, 1.0);
        calculateCoefficients();
    }
    FloatType getSustainLevel() const {
        return sustainLevel;
    }
    void setReleaseTime(double timeSeconds) {
        releaseTime = timeSeconds;
        calculateCoefficients();
    }
    FloatType getReleaseTime() const {
        return releaseTime;
    }
};
//==============================================================================
// Utility class for managing multiple envelope instances 
template<typename EnvelopeType>
class EnvelopeManager {
public:
    EnvelopeManager(size_t maxVoices = 16) : envelopes(maxVoices) {}
    void setSampleRate(double sampleRate) {
        for (auto& env : envelopes) {
            env.setSampleRate(sampleRate);
        }
    }
    EnvelopeType* allocateEnvelope() {
        for (auto& env : envelopes) {
            if (!env.getIsActive()) {
                env.reset();
                return &env;
            }
        }
        return nullptr; // All envelopes are in use
    }
    void processAll() {
        for (auto& env : envelopes) {
            if (env.getIsActive()) {
                env.process();
            }
        }
    }
    size_t getActiveCount() const {
        size_t count = 0;
        for (const auto& env : envelopes) {
            if (env.getIsActive()) count++;
        }
        return count;
    }
private:
    std::vector<EnvelopeType> envelopes;
};
#ifndef ESP_PLATFORM
    }}} // namespace VST3
#endif