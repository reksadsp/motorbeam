#include "esp_fxobjects.h"
#include <cmath>
#include <cstring>

using namespace std;

// Constants
constexpr double PI = 3.14159265358979323846;
constexpr double TWOPI = 2.0 * PI;
constexpr double ONEOVERSQRT2 = 0.70710678118654752440;

// ============================================================================
// AudioFilter Implementation
// ============================================================================

AudioFilter::AudioFilter() {
    clear();
}

AudioFilter::~AudioFilter() {
    // Cleanup if needed
}

void AudioFilter::reset(FloatType sampleRate) {
    sampleRate_ = sampleRate > 0.0 ? sampleRate : 44100.0;
    calculateCoefficients();
    clear();
}

void AudioFilter::setParameters(const AudioFilterParameters& params) {
    if (currentParams_.algorithm != params.algorithm || 
        currentParams_.fc != params.fc ||
        currentParams_.Q != params.Q ||
        currentParams_.boostCut_dB != params.boostCut_dB) {
        
        currentParams_ = params;
        calculateCoefficients();
    }
}

// processAudioSample and processBlock are now implemented in the header file

void AudioFilter::calculateCoefficients() {
    // Reset coefficients
    a0_ = 1.0;
    a1_ = a2_ = b0_ = b1_ = b2_ = 0.0;
    
    // Pre-calculate common values
    const FloatType w0 = TWOPI * currentParams_.fc / sampleRate_;
    const FloatType sin_w0 = sin(w0);
    const FloatType cos_w0 = cos(w0);
    const FloatType alpha = sin_w0 / (2.0 * currentParams_.Q);
    const FloatType A = pow(10.0, currentParams_.boostCut_dB / 40.0);
    
    // Calculate coefficients based on filter type
    switch (currentParams_.algorithm) {
        case filterAlgorithm::kLPF1: {
            // 1st order lowpass: H(s) = 1 / (s + 1)
            FloatType alpha = 1.0 / (1.0 + 1.0 / (w0 * currentParams_.Q));
            b0_ = alpha;
            b1_ = 0.0;
            b2_ = 0.0;
            a1_ = alpha - 1.0;
            a2_ = 0.0;
            break;
        }
        
        case filterAlgorithm::kLPF2: {
            // 2nd order lowpass: H(s) = 1 / (s^2 + s/Q + 1)
            b0_ = (1.0 - cos_w0) / 2.0;
            b1_ = 1.0 - cos_w0;
            b2_ = (1.0 - cos_w0) / 2.0;
            a0_ = 1.0 + alpha;
            a1_ = -2.0 * cos_w0;
            a2_ = 1.0 - alpha;
            break;
        }
        
        case filterAlgorithm::kHPF1: {
            // 1st order highpass: H(s) = s / (s + 1)
            FloatType alpha = 1.0 / (1.0 + w0 * currentParams_.Q);
            b0_ = 1.0 - alpha;
            b1_ = 0.0;
            b2_ = 0.0;
            a1_ = alpha - 1.0;
            a2_ = 0.0;
            break;
        }
        
        case filterAlgorithm::kHPF2: {
            // 2nd order highpass: H(s) = s^2 / (s^2 + s/Q + 1)
            b0_ = (1.0 + cos_w0) / 2.0;
            b1_ = -(1.0 + cos_w0);
            b2_ = (1.0 + cos_w0) / 2.0;
            a0_ = 1.0 + alpha;
            a1_ = -2.0 * cos_w0;
            a2_ = 1.0 - alpha;
            break;
        }
        
        // Add more filter types as needed...
        
        default:
            // Default to bypass
            b0_ = 1.0;
            b1_ = b2_ = a1_ = a2_ = 0.0;
            break;
    }
    
    // Normalize coefficients
    if (a0_ != static_cast<SampleType>(1.0)) {
        b0_ /= a0_;
        b1_ /= a0_;
        b2_ /= a0_;
        a1_ /= a0_;
        a2_ /= a0_;
    }
}

void AudioFilter::clear() {
    x1_ = x2_ = 0.0;
    y1_ = y2_ = 0.0;
}
