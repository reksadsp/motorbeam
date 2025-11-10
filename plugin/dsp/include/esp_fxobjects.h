#ifndef ESP_FXOBJECTS_H
#define ESP_FXOBJECTS_H

#include "afk_types.h"
#include <cstdint>

// Use FloatType for audio samples to avoid conflicts
#ifdef ESP_PLATFORM
    using SampleType = FloatType;
#else
    using SampleType = FloatType;
#endif

// Filter types used by the processor
enum class filterAlgorithm {
    kLPF1P, 
    kLPF1,  // 1st order lowpass
    kLPF2,  // 2nd order lowpass
    kHPF1,  // 1st order highpass
    kHPF2,  // 2nd order highpass
    kBPF2,  // 2nd order bandpass
    kBSF2,  // 2nd order bandstop/notch
    kButterLPF2, 
    kButterHPF2, 
    kButterBPF2,
    kButterBSF2, 
    kMMALPF2, 
    kMMALPF2B,
    kLowShelf,
    kHighShelf,
    kNCQParaEQ,
    kCQParaEQ,
    kLWRLPF2,
    kAPF1,
    kAPF2,
    kResonA,
    kResonB,
    kMatchLP2A, 
    kMatchLP2B, 
    kMatchBP2A, 
    kMatchBP2B,
    kMatchHP,
    kImpInvLP1,
    kImpInvLP2
};
// --- you will add more here...

// Filter parameters structure
struct AudioFilterParameters {
    filterAlgorithm algorithm = filterAlgorithm::kLPF1;
    FloatType fc = 1000.0;       // Cutoff frequency (Hz)
    FloatType Q = 0.707;         // Q factor
    FloatType boostCut_dB = 0.0; // Boost/cut in dB for shelving/peak filters
    
    // Default constructor
    AudioFilterParameters() = default;
    
    // Explicitly define copy constructor and assignment operator
    AudioFilterParameters(const AudioFilterParameters&) = default;
    AudioFilterParameters& operator=(const AudioFilterParameters&) = default;
    
    // Move constructor and assignment
    AudioFilterParameters(AudioFilterParameters&&) = default;
    AudioFilterParameters& operator=(AudioFilterParameters&&) = default;
    
    ~AudioFilterParameters() = default;
};

// Audio filter class
class AudioFilter {
public:
    AudioFilter();
    ~AudioFilter();
    
    // Delete copy constructor and assignment
    AudioFilter(const AudioFilter&) = delete;
    AudioFilter& operator=(const AudioFilter&) = delete;
    
    // Move constructor and assignment
    AudioFilter(AudioFilter&&) = delete;
    AudioFilter& operator=(AudioFilter&&) = delete;
    
    // Public interface
    void reset(FloatType sampleRate);
    void setParameters(const AudioFilterParameters& params);
    SampleType processAudioSample(SampleType input) {
        // Direct Form I implementation
        SampleType output = b0_ * input + b1_ * x1_ + b2_ * x2_ - a1_ * y1_ - a2_ * y2_;
        
        // Update state variables
        x2_ = x1_;
        x1_ = input;
        y2_ = y1_;
        y1_ = output;
        
        return output;
    }
    
    // Process a block of samples
    void processBlock(SampleType* input, SampleType* output, int numSamples) {
        for (int i = 0; i < numSamples; ++i) {
            output[i] = processAudioSample(input[i]);
        }
    }
    
    // Sample rate management
    FloatType getSampleRate() const { return sampleRate_; }
    void setSampleRate(FloatType sampleRate) {
        if (sampleRate > 0.0 && sampleRate != sampleRate_) {
            sampleRate_ = sampleRate;
            calculateCoefficients();
        }
    }
    
private:
    // Filter state variables
    FloatType sampleRate_ = 48000.0;
    AudioFilterParameters currentParams_;
    
    // Filter coefficients
    SampleType a0_ = 1.0, a1_ = 0.0, a2_ = 0.0;
    SampleType b0_ = 1.0, b1_ = 0.0, b2_ = 0.0;
    
    // State variables
    SampleType x1_ = 0.0, x2_ = 0.0; // Input history
    SampleType y1_ = 0.0, y2_ = 0.0; // Output history
    
    // Internal methods
    void calculateCoefficients();
    void clear();
};

#endif // ESP_FXOBJECTS_H
