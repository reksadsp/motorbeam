#pragma once

#include "afk_types.h"
#include "afk_noise.h"
#include "afk_sweep.h"
#include "afk_pcm.h"
#include "afk_envelope.h"
#include "afk_oscillator.h"
#include <cmath>
#include <algorithm>

#ifdef ESP_PLATFORM
    using FloatType = float;
#else 
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
    using FloatType = double;
#endif

// Forward declaration for VoiceNode
template <class SamplePrecision>
class Voice;
template <class SamplePrecision>
class VoiceNode;

// Custom chained list node for voice instances
template <class SamplePrecision>
class VoiceNode {
public:
    VoiceNode* next;
    std::unique_ptr<Voice<SamplePrecision>> voice;
    VoiceNode() : next(nullptr), voice(nullptr) {}
};

// Utility class for managing multiple voice instances using custom chained list
template<typename SamplePrecision>
class VoiceManager {
public:
    VoiceManager() : head(nullptr), tail(nullptr), voiceNumber(1), activeCount(0) {
        // Start with empty list
    }
    ~VoiceManager() {
        VoiceNode<SamplePrecision>* current = head;
        while (current) {
            VoiceNode<SamplePrecision>* next = current->next;
            delete current;
            current = next;
        }
    }
    void initialize(double sampleRate, double frequency) {
        VoiceNode<SamplePrecision>* current = head;
        while (current) {
            if (current->voice) {
                current->voice->initialize(sampleRate, frequency);
            }
            current = current->next;
        }
    }
    void setupProcessing(double sampleRate) {
        VoiceNode<SamplePrecision>* current = head;
        while (current) {
            if (current->voice) {
                current->voice->setupProcessing(sampleRate);
            }
            current = current->next;
        }
    } 
    std::unique_ptr<Voice<SamplePrecision>> allocateVoice() {
        // Create new node
        VoiceNode<SamplePrecision>* node = new VoiceNode<SamplePrecision>();
        if (!head) {
            head = node;
            tail = node;
        } else {
            tail->next = node;
            tail = node;
        }
        // Create new voice
        node->voice = std::make_unique<Voice<SamplePrecision>>();
        node->voice->isActive = true;
        activeCount++;
        voiceNumber++;
        return std::move(node->voice);
    }
    void deallocateVoice(std::unique_ptr<Voice<SamplePrecision>>& voice) {
        if (!voice) return;
        VoiceNode<SamplePrecision>* current = head;
        VoiceNode<SamplePrecision>* prev = nullptr;
        // Find the node containing this voice
        while (current && current->voice.get() != voice.get()) {
            prev = current;
            current = current->next;
        }
        if (current) {
            // Remove node from list
            if (!prev) {
                head = current->next;
            } else {
                prev->next = current->next;
            }
            if (!current->next) {
                tail = prev;
            }
            // Delete node and voice
            delete current;
            activeCount--;
            voiceNumber--;
        }
    }
    void resetAll() {
        VoiceNode<SamplePrecision>* current = head;
        while (current) {
            current->voice.reset();
            current = current->next;
        }
    }
    size_t getActiveCount() const {
        return activeCount;
    } 
    void setActiveVoiceNumber(int value) { 
        VoiceNode<SamplePrecision>* current = head;
        value = std::clamp(value, 1, 8);
        
        // Enable voices until we reach the desired count
        for (int i = 0; i < voiceNumber && current; i++) {
            if (current->voice) {  // Check if voice exists
                if (activeCount < value && !current->voice->isActive && i < value) {
                    current->voice->isActive = true;
                    activeCount++;
                } else if (activeCount > value && current->voice->isActive) {
                    current->voice->isActive = false;
                    activeCount--;
                }
            }
            current = current->next;
        }
    }
private:
    VoiceNode<SamplePrecision>* head = nullptr;
    VoiceNode<SamplePrecision>* tail = nullptr;
    static constexpr size_t MAX_VOICES = 16;
    size_t voiceNumber;
    size_t activeCount;
};

template <class SamplePrecision>
class Voice {
public:
    bool isActive = false;
    //--- ---------------------------------------------------------------------
    // Parameter values
    //--- ---------------------------------------------------------------------
    bool useTransient = false;
    int transientType = 0;
    SamplePrecision transientLevel = 0.0;
    //--- ---------------------------------------------------------------------
    bool useOscillator = false;
    FloatType waveshape = 0.0;  // 0.0 = sine, 1.0 = triangle
    SamplePrecision oscillatorLevel = 0.0;
    //--- ---------------------------------------------------------------------
    bool useSweep = false;
    typename Sweep<SamplePrecision>::Shape sweepShape = Sweep<SamplePrecision>::Shape::Linear;
    FloatType sweepTime = 0.1;
    //--- ---------------------------------------------------------------------
    bool useNoise = false;
    int noiseType = 0;
    FloatType filteredNoiseColor = 0.0;
    SamplePrecision noiseLevel = 0.0;
    //--- ---------------------------------------------------------------------
    int volumeEnvelopeType = 0;
    //--- ---------------------------------------------------------------------
    FloatType attackTime = 0.1;
    FloatType decayTime = 0.1;
    FloatType releaseTime = 1;
    FloatType sustainLevel = 0.5;
    // Envelopes 
    std::unique_ptr<D<SamplePrecision>> d;
    std::unique_ptr<DR<SamplePrecision>> dr;
    std::unique_ptr<AR<SamplePrecision>> ar;
    std::unique_ptr<ASR<SamplePrecision>> asr;
    std::unique_ptr<ADSR<SamplePrecision>> adsr;
    Voice() : isActive(false), 
              useTransient(false), transientType(0), transientLevel(0.0), 
              useOscillator(false), waveshape(0.0), oscillatorLevel(0.0),
              useSweep(false), sweepShape(Sweep<SamplePrecision>::Shape::Linear), sweepTime(0.1),
              useNoise(false), noiseType(0), filteredNoiseColor(0.0), noiseLevel(0.0) { 
        d = nullptr;
        dr = nullptr;
        ar = nullptr;
        asr = nullptr;
        adsr = nullptr;
        oscA = nullptr;
        oscB = nullptr;
        pcm = nullptr;
        wn = nullptr;
        pn = nullptr;
        bn = nullptr;
        swA = nullptr;
        swB = nullptr;
        d = std::make_unique<D<SamplePrecision>>();
        dr = std::make_unique<DR<SamplePrecision>>();
        ar = std::make_unique<AR<SamplePrecision>>();
        asr = std::make_unique<ASR<SamplePrecision>>();
        adsr = std::make_unique<ADSR<SamplePrecision>>();
        oscA = std::make_unique<Oscillator<SamplePrecision>>();
        oscB = std::make_unique<Oscillator<SamplePrecision>>();
        pcm = std::make_unique<PCMPlayer<SamplePrecision>>(1);
        wn = std::make_unique<WhiteNoise<SamplePrecision>>();
        pn = std::make_unique<PinkNoise<SamplePrecision>>();
        bn = std::make_unique<BrownNoise<SamplePrecision>>();
        swA = std::make_unique<FrequencySweep<SamplePrecision>>();
        swB = std::make_unique<FrequencySweep<SamplePrecision>>();
    }
    ~Voice() {
        reset();
    }
    void reset() {
        d.reset();
        dr.reset();
        ar.reset();
        asr.reset();
        adsr.reset();
        oscA.reset();
        oscB.reset();
        pcm.reset();
        wn.reset();
        pn.reset();
        bn.reset();
        swA.reset();
        swB.reset();
    }
    void initialize(FloatType SampleRate, FloatType Frequency) {    
        // Initialize sampler
        if (pcm) {
            pcm->initialize(SampleRate, Frequency);
        }
        // Initialize oscillators
        if (oscA && oscB) {
            oscA->initialize(SampleRate, Frequency);
            oscB->initialize(SampleRate, Frequency);
        }
        // Initialize sweep
        if (swA && swB) {
            // Set default sweep parameters
            swA->setDuration(sweepTime);
            swA->setShape(sweepShape);
            swB->setDuration(sweepTime);
            swB->setShape(sweepShape);
        }
    }
    void setupProcessing(FloatType SampleRate) {
        if (d && dr && ar && asr && adsr && oscA && oscB && pcm && wn && pn && bn && swA && swB) {
            d->setSampleRate(SampleRate);
            dr->setSampleRate(SampleRate);
            ar->setSampleRate(SampleRate);
            asr->setSampleRate(SampleRate);
            adsr->setSampleRate(SampleRate);
            oscA->setSampleRate(SampleRate);
            oscB->setSampleRate(SampleRate);
            pcm->setSampleRate(SampleRate);
            swA->setSampleRate(SampleRate);
            swB->setSampleRate(SampleRate);
            // white and pink doens't need sample rate
            bn->setSampleRate(SampleRate);
        }
    }
    void setGate(bool gate) {
        pcm->setGate(gate);
        swA->setGate(gate);
        swB->setGate(gate);
        d->setGate(gate);
        dr->setGate(gate);
        ar->setGate(gate);
        asr->setGate(gate);
        adsr->setGate(gate);
    }
    bool getGate() {
        return pcm->getGate();
    }

    SamplePrecision processAudioSample(FloatType Frequency) {
        SamplePrecision sample = 0.0f;
        if (!isActive) return sample; 
        // Get number of sources
        uint32_t numSources = useTransient + useOscillator + useNoise;
        // Generate sound
        oscA->setFrequency(Frequency);
        oscB->setFrequency(Frequency);
        //==============================================================================
        if (useTransient)
        {
            pcm->setFrequency(Frequency);
            pcm->incrementPhase();
            sample += pcm->getSample() * transientLevel;
        }
        //==============================================================================
        if (useSweep)
        {
            swA->setFrequencyRange(Frequency + 500.0, Frequency);
            oscA->setFrequency(swA->getCurrentFrequency());
            swB->setFrequencyRange(Frequency + 500.0, Frequency);
            oscB->setFrequency(swB->getCurrentFrequency());
        }
        //==============================================================================
        if (useOscillator)
        {
            oscA->incrementPhase();
            oscB->incrementPhase();
            sample += oscA->getSample() * oscillatorLevel;
        }
        //==============================================================================
        if (useNoise)
        {
            if (noiseType) 
            {
                sample += ((filteredNoiseColor * pn->getSample())+(1-filteredNoiseColor) * bn->getSample()) * noiseLevel; 
            } else {
                sample += wn->getSample() * noiseLevel; 
            }
        } 
        // Mix sources
        SamplePrecision totalSourceVolume = transientLevel + oscillatorLevel + noiseLevel;
        sample /= totalSourceVolume;
        //sample = adsr->processAudioSample(sample);
        return sample;
    }
    //--- ---------------------------------------------------------------------
    // DSP Objects
    //--- ---------------------------------------------------------------------
    // Oscilator 
    std::unique_ptr<Oscillator<SamplePrecision>> oscA;
    std::unique_ptr<Oscillator<SamplePrecision>> oscB;
    // PCM Transients
    std::unique_ptr<PCMPlayer<SamplePrecision>> pcm;
    // Noise sources
    std::unique_ptr<WhiteNoise<SamplePrecision>> wn;
    std::unique_ptr<PinkNoise<SamplePrecision>> pn;
    std::unique_ptr<BrownNoise<SamplePrecision>> bn;
    // Frequency sweep
    std::unique_ptr<FrequencySweep<SamplePrecision>> swA;
    std::unique_ptr<FrequencySweep<SamplePrecision>> swB; 
};
#ifndef ESP_PLATFORM
}
}
}
#endif