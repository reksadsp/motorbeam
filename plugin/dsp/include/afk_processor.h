#pragma once

#include "afk_types.h"
#include <memory>
#include "afk_noise.h"
#include "afk_sweep.h"
#include "afk_sampler.h"
#include "afk_envelope.h"
#include "afk_oscillator.h"
#include "afk_mixer.h"
#include "afk_voice.h"

#ifdef ESP_PLATFORM
    #include "esp_fxobjects.h"
    // ESP32 specific includes
    #include "esp_plugin.h"
    struct ProcessSetup;
    struct ProcessData;
    using SampleType = FloatType;
#else
    #include "fxobjects.h"
    // VST3 specific includes
    #include <pluginterfaces/base/funknown.h>
    #include <pluginterfaces/base/ustring.h>
    #include <pluginterfaces/base/ibstream.h>
    #include <pluginterfaces/base/ftypes.h>
    #include <pluginterfaces/vst/ivstcomponent.h>
    #include <pluginterfaces/vst/ivsteditcontroller.h>
    #include <pluginterfaces/vst/ivstparameterchanges.h>
    #include <pluginterfaces/vst/ivstaudioprocessor.h>
    #include <pluginterfaces/vst/ivstautomationstate.h>
    #include <pluginterfaces/vst/ivstprocesscontext.h>
    #include <public.sdk/source/vst/vstparameters.h>
    #include <public.sdk/source/vst/vstaudioeffect.h>
    #include "afk_controller.h"
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
    using SampleType = FloatType;
#endif

#define MAX_CHANNELS 16
//--- ---------------------------------------------------------------------
// Base Class defining the cross-platform interface
//--- ---------------------------------------------------------------------
class Processor : public AudioEffect {
public:
    Processor();
    ~Processor();
    static const FUID cid; 
    static bool embedded; 
    static FUnknown* createInstance(void*) { return (IAudioProcessor*)new Processor(); }; 
    // MIDI controls
    int ccVolume = 100;      // CC7 - Volume
    int ccPan = 64;          // CC10 - Pan
    int ccModulation = 0;    // CC1 - Modulation
    int ccExpression = 127;  // CC11 - Expression
    int ccSustain = 0;       // CC64 - Sustain Pedal
    int ccPortamento = 0;    // CC65 - Portamento Time
    int ccPitchBend = 8192;  // Pitch Bend (14-bit value, 8192 is center)
    // AudioEffect overrides
    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE;
    tresult PLUGIN_API getControllerClassId(TUID classId) SMTG_OVERRIDE;
    tresult PLUGIN_API terminate() SMTG_OVERRIDE;
    tresult PLUGIN_API setActive(TBool state) SMTG_OVERRIDE;
    tresult PLUGIN_API setupProcessing(ProcessSetup& newSetup);
    tresult PLUGIN_API canProcessSampleSize(int32 symbolicSampleSize) SMTG_OVERRIDE;
    tresult PLUGIN_API process(ProcessData& data);
    tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE;
    //------------------------------------------------------------------------
    // Inline helper methods 
    //------------------------------------------------------------------------
    // Helper function for filter type calculation
    inline filterAlgorithm getFilterType(ParamValue value) const;
    inline FloatType normalizedToTime(ParamValue normalized, FloatType minTime, FloatType maxTime) const; 
    inline ParamValue timeToNormalized(FloatType timeValue, FloatType minTime, FloatType maxTime) const;
    inline FloatType normalizedToFrequency(ParamValue normalized, FloatType minFrequency, FloatType maxFrequency) const;
    inline ParamValue frequencyToNormalized(FloatType frequency, FloatType minFrequency, FloatType maxFrequency) const;
    inline FloatType normalizedToIndex(ParamValue normalized, FloatType minIndex, FloatType maxIndex) const;
    inline ParamValue indexToNormalized(FloatType indexValue, FloatType minIndex, FloatType maxIndex) const;
    inline FloatType normalizedToVolume(ParamValue normalized, FloatType minVolume, FloatType maxVolume) const;
    inline ParamValue volumeToNormalized(FloatType volumeValue, FloatType minVolume, FloatType maxVolume) const;
    inline FloatType normalizedToBool(ParamValue normalized) const;
    inline ParamValue boolToNormalized(FloatType boolValue) const;
    //--- ---------------------------------------------------------------------
    // Parameters Processing
    //--- ---------------------------------------------------------------------
    bool getDrumbeamGate();
    void setDrumbeamGate(bool gate);
    void processDrumbeamParameterChanges(float position, float force);
    //------------------------------------------------------------------------
    // Parameter default values (matching processor defaults)
    //------------------------------------------------------------------------
    static constexpr FloatType kDefaultTimeValue = 0.1;      // 100ms
    static constexpr FloatType kDefaultCutoff = 5000.0;      // 5kHz
    static constexpr FloatType kDefaultResonance = 0.707;    // Q by default
    static constexpr FloatType kDefaultMix = 1.0;            // 1 by default
    static constexpr FloatType kDefaultIndex = 1.0;          // 1 by default
    static constexpr FloatType kDefaultVolume = -6.0;        // -6dB by default
    // Parameter ranges
    static constexpr FloatType kMinTimeValue = 0.001;        // 1ms minimum
    static constexpr FloatType kMaxTimeValue = 1.0;          // 1s maximum
    static constexpr FloatType kMaxReleaseTime = 15.0;       // 15s maximum for release
    static constexpr FloatType kMinFrequency = 20.0;         // 20Hz minimum
    static constexpr FloatType kMaxFrequency = 20000.0;      // 20kHz maximum
    static constexpr FloatType kMinIndex = 1.0;              // 1 minimum
    static constexpr FloatType kMaxIndex = 8.0;              // 8 maximum
    static constexpr FloatType kMinVolume = -120.0;          // -120dB minimum
    static constexpr FloatType kMaxVolume = 6.0;             // 0dB maximum
protected:
    //--- ---------------------------------------------------------------------
    // Audio objects
    //--- ---------------------------------------------------------------------
    SampleType PREsample[MAX_CHANNELS];
    SampleType POSTsample[MAX_CHANNELS];
    //--- ---------------------------------------------------------------------
    // Drum Voice Objects
    //--- ---------------------------------------------------------------------
    std::unique_ptr<VoiceManager<SampleType>> engine;
    std::unique_ptr<Voice<SampleType>> voice[16];
    //--- ---------------------------------------------------------------------
    // Mixer Objects
    //--- ---------------------------------------------------------------------
    std::unique_ptr<Mixer<SampleType>> mixer;
    std::unique_ptr<MixerChannel<SampleType>> channel[16]; 
    //--- ---------------------------------------------------------------------
    // FX Objects
    //--- ---------------------------------------------------------------------
    AudioFilter* fL;
    AudioFilter* fR;
    AudioFilterParameters fParams;
    filterAlgorithm fAlgo;
    //--- ---------------------------------------------------------------------
    // Parameters Processing
    //--- ---------------------------------------------------------------------
    void processParameterChanges(IParameterChanges* paramChanges);
    void processMidiEvents(IEventList* eventList);
    //--- ---------------------------------------------------------------------
    // Parameter values
    //--- ---------------------------------------------------------------------
    int currentNote = -1;
    int currentOutputChannels = 2;
    FloatType currentVelocity = 0.0f;
    FloatType oscillatorPhase = 0.0;
    FloatType currentFrequency = 70.0;
    FloatType currentSampleRate = 48000.0;
    //--- ---------------------------------------------------------------------
    int voiceSelect = 0;
    int voiceNumber = 1;
    FloatType voiceLevel = 1.0;
    FloatType voicePan = 0.0;
    //--- ---------------------------------------------------------------------
    bool useFilter = false;
    filterAlgorithm filterType = filterAlgorithm::kLPF2;
    FloatType filterCutoff = kDefaultCutoff;
    FloatType filterResonance = kDefaultResonance;
    FloatType filterMix = 0.0;
    //--- ---------------------------------------------------------------------
    bool useFilterEnvelope = false;
    int filterEnvelopeType = 0;
    FloatType filterEnvelopeAttackTime = 0.1;
    FloatType filterEnvelopeDecayTime = 0.1;
    FloatType filterEnvelopeSustainLevel = 0.5;
    FloatType filterEnvelopeReleaseTime = 1.0;
    //--- ---------------------------------------------------------------------
    FloatType attackTime = 0.1;
    FloatType decayTime = 0.1;
    FloatType sustainLevel = 0.5;
    FloatType releaseTime = 1.0;
};
//------------------------------------------------------------------------
// Inline helper method implementations
//------------------------------------------------------------------------
// Helper function for filter type calculation
inline filterAlgorithm Processor::getFilterType(ParamValue value) const {
    int filterIndex = static_cast<int>(normalizedToIndex(value, 0, 30));
    filterIndex = std::clamp(filterIndex, 0, 30);
    return static_cast<filterAlgorithm>(filterIndex);
}
// Time conversion methods
inline FloatType Processor::normalizedToTime(ParamValue normalized, FloatType minTime, FloatType maxTime) const
{
    // Logarithmic scaling for time parameters (more precision at lower values)
    FloatType logMin = std::log(minTime);
    FloatType logMax = std::log(maxTime);
    return std::exp(logMin + normalized * (logMax - logMin));
}
inline ParamValue Processor::timeToNormalized(FloatType timeValue, FloatType minTime, FloatType maxTime) const
{
    // Inverse logarithmic scaling
    FloatType logMin = std::log(minTime);
    FloatType logMax = std::log(maxTime);
    FloatType logValue = std::log(std::max(minTime, std::min(maxTime, timeValue)));
    return (logValue - logMin) / (logMax - logMin);
}
// Frequency conversion methods
inline FloatType Processor::normalizedToFrequency(ParamValue normalized, FloatType minFrequency, FloatType maxFrequency) const
{
    // Logarithmic scaling for frequency parameters
    FloatType logMin = std::log(minFrequency);
    FloatType logMax = std::log(maxFrequency);
    return std::exp(logMin + normalized * (logMax - logMin));
}
inline ParamValue Processor::frequencyToNormalized(FloatType frequency, FloatType minFrequency, FloatType maxFrequency) const
{
    // Inverse logarithmic scaling for frequency parameters
    FloatType logMin = std::log(minFrequency);
    FloatType logMax = std::log(maxFrequency);
    FloatType logValue = std::log(std::max(minFrequency, std::min(maxFrequency, frequency)));
    return (logValue - logMin) / (logMax - logMin);
}
// Index conversion methods
inline FloatType Processor::normalizedToIndex(ParamValue normalized, FloatType minIndex, FloatType maxIndex) const
{
    return std::abs(normalized * maxIndex);
}
inline ParamValue Processor::indexToNormalized(FloatType indexValue, FloatType minIndex, FloatType maxIndex) const
{
    return (indexValue - minIndex) / (maxIndex - minIndex);
}
// Volume conversion methods using dB scale (-120 to 0 dB)
inline FloatType Processor::normalizedToVolume(ParamValue normalized, FloatType minVolume, FloatType maxVolume) const
{
    // Map normalized [0,1] to dB [-120, 0]
    FloatType dB = minVolume + normalized * (maxVolume - minVolume);
    // Convert dB to linear scale
    return std::pow(10.0f, dB / 20.0f);
}
inline ParamValue Processor::volumeToNormalized(FloatType volumeValue, FloatType minVolume, FloatType maxVolume) const
{
    // Convert linear scale to dB
    FloatType dB = 20.0f * std::log10(volumeValue);
    // Map dB [-120, 0] to normalized [0,1]
    return (dB - minVolume) / (maxVolume - minVolume);
}
// Bool conversion methods
inline FloatType Processor::normalizedToBool(ParamValue normalized) const
{
    return normalized > 0.5 ? 1.0 : 0.0;
}
inline ParamValue Processor::boolToNormalized(FloatType boolValue) const
{
    return boolValue > 0.5 ? 1.0 : 0.0;
}

#ifndef ESP_PLATFORM
    }}} // namespaces
#endif
