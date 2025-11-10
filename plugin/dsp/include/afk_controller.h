#pragma once

#include "afk_types.h"

#include "public.sdk/source/vst/vsteditcontroller.h"
//#include "public.sdk/source/vst/vstparameters.h"
#include "pluginterfaces/base/ustring.h"
#include "base/source/fstreamer.h"
#include "base/source/fstring.h"
//#include "pluginterfaces/vst/ivsteditcontroller.h"
#include <stdio.h>
#include <cmath>

namespace Steinberg {
namespace Vst {
namespace Afk {
// Parameter IDs (must match processor.h)
//------------------------------------------------------------------------
enum {
    kVoiceNumber = 0,
    kVoiceSelect,        // 1-8
    kVoiceLevel,
    kVoicePan,
    kUseTransient,
    kTransientLevel,
    kTransientType,
    kUseOscillator,
    kOscillatorLevel,
    kWaveshape,          // sine or triangle
    kUseSweep,
    kSweepShape,         // linear, exponential, logarithmic, sinusoidal, sigmoid
    kSweepTime,
    kUseNoise,
    kNoiseLevel,
    kNoiseType,          // white or filtered
    kFilteredNoiseColor, // pink or brown
    kUseFilter,
    kFilterMix,
    kFilterType,
    kFilterCutoff,
    kFilterResonance,
    kUseFilterEnvelope,
    kFilterEnvelopeType,
    kVolumeEnvelopeType,
    kAttackTime,
    kDecayTime,
    kSustainLevel,
    kReleaseTime,
    kNumParameters
};
//------------------------------------------------------------------------
// Parameter Tags for identification
//------------------------------------------------------------------------
namespace ParameterTags {
    // Parameters Titles
    const Steinberg::Vst::String128 kVoiceNumberTitle = STR16("Voice Number");
    const Steinberg::Vst::String128 kVoiceSelectTitle = STR16("Voice Select");        // 1-8
    const Steinberg::Vst::String128 kVoiceLevelTitle = STR16("Voice Level");
    const Steinberg::Vst::String128 kVoicePanTitle = STR16("Voice Pan");
    const Steinberg::Vst::String128 kUseTransientTitle = STR16("Use Transient");
    const Steinberg::Vst::String128 kTransientLevelTitle = STR16("Transient Level");
    const Steinberg::Vst::String128 kTransientTypeTitle = STR16("Transient Type");
    const Steinberg::Vst::String128 kUseOscillatorTitle = STR16("Use Oscillator");
    const Steinberg::Vst::String128 kOscillatorLevelTitle = STR16("Oscillator Level");
    const Steinberg::Vst::String128 kWaveshapeTitle = STR16("Waveshape");          // sine or triangle
    const Steinberg::Vst::String128 kUseSweepTitle = STR16("Use Sweep");
    const Steinberg::Vst::String128 kSweepShapeTitle = STR16("Sweep Shape");         // linear, exponential, logarithmic, sinusoidal, sigmoid
    const Steinberg::Vst::String128 kSweepTimeTitle = STR16("Sweep Time");
    const Steinberg::Vst::String128 kUseNoiseTitle = STR16("Use Noise");
    const Steinberg::Vst::String128 kNoiseLevelTitle = STR16("Noise Level");
    const Steinberg::Vst::String128 kNoiseTypeTitle = STR16("Noise Type");          // white or filtered
    const Steinberg::Vst::String128 kFilteredNoiseColorTitle = STR16("Filtered Noise Color"); // pink or brown
    const Steinberg::Vst::String128 kUseFilterTitle = STR16("Use Filter");
    const Steinberg::Vst::String128 kFilterMixTitle = STR16("Filter Mix");
    const Steinberg::Vst::String128 kFilterTypeTitle = STR16("Filter Type");
    const Steinberg::Vst::String128 kFilterCutoffTitle = STR16("Filter Cutoff");
    const Steinberg::Vst::String128 kFilterResonanceTitle = STR16("Filter Resonance");
    const Steinberg::Vst::String128 kUseFilterEnvelopeTitle = STR16("Use Filter Envelope");
    const Steinberg::Vst::String128 kFilterEnvelopeTypeTitle = STR16("Filter Envelope Type");
    const Steinberg::Vst::String128 kVolumeEnvelopeTypeTitle = STR16("Volume Envelope Type");
    const Steinberg::Vst::String128 kAttackTimeTitle = STR16("Attack");
    const Steinberg::Vst::String128 kDecayTimeTitle = STR16("Decay");  
    const Steinberg::Vst::String128 kSustainLevelTitle = STR16("Sustain");
    const Steinberg::Vst::String128 kReleaseTimeTitle = STR16("Release");
    // Parameters Short Titles
    const Steinberg::Vst::String128 kVoiceNumberShort = STR16("VNum");
    const Steinberg::Vst::String128 kVoiceSelectShort = STR16("VSel");        // 1-8
    const Steinberg::Vst::String128 kVoiceLevelShort = STR16("VLev");
    const Steinberg::Vst::String128 kVoicePanShort = STR16("VPan");
    const Steinberg::Vst::String128 kUseTransientShort = STR16("UTran");
    const Steinberg::Vst::String128 kTransientLevelShort = STR16("TrLev");
    const Steinberg::Vst::String128 kTransientTypeShort = STR16("TrTyp");
    const Steinberg::Vst::String128 kUseOscillatorShort = STR16("UOsc");
    const Steinberg::Vst::String128 kOscillatorLevelShort = STR16("OscLev");
    const Steinberg::Vst::String128 kWaveshapeShort = STR16("Wshp");          // sine or triangle
    const Steinberg::Vst::String128 kUseSweepShort = STR16("USweep");
    const Steinberg::Vst::String128 kSweepShapeShort = STR16("SwShp");         // linear, exponential, logarithmic, sinusoidal, sigmoid
    const Steinberg::Vst::String128 kSweepTimeShort = STR16("SwTim");
    const Steinberg::Vst::String128 kUseNoiseShort = STR16("UNoi");
    const Steinberg::Vst::String128 kNoiseLevelShort = STR16("NLev");
    const Steinberg::Vst::String128 kNoiseTypeShort = STR16("NTyp");          // white or filtered
    const Steinberg::Vst::String128 kFilteredNoiseColorShort = STR16("NCol"); // pink or brown
    const Steinberg::Vst::String128 kUseFilterShort = STR16("UFil");
    const Steinberg::Vst::String128 kFilterMixShort = STR16("FMix");
    const Steinberg::Vst::String128 kFilterTypeShort = STR16("FTyp");
    const Steinberg::Vst::String128 kFilterCutoffShort = STR16("FCut");
    const Steinberg::Vst::String128 kFilterResonanceShort = STR16("FRes");
    const Steinberg::Vst::String128 kUseFilterEnvelopeShort = STR16("UFEnv");
    const Steinberg::Vst::String128 kFilterEnvelopeTypeShort = STR16("FEType");
    const Steinberg::Vst::String128 kVolumeEnvelopeTypeShort = STR16("VEType");
    const Steinberg::Vst::String128 kAttackTimeShort = STR16("Atk");
    const Steinberg::Vst::String128 kDecayTimeShort = STR16("Dec");  
    const Steinberg::Vst::String128 kSustainLevelShort = STR16("Sus");
    const Steinberg::Vst::String128 kReleaseTimeShort = STR16("Rel");

    const Steinberg::Vst::String128 kVoiceNumberUnits = STR16("1-8");
    const Steinberg::Vst::String128 kVoiceSelectUnits = STR16("1-8");        // 1-8
    const Steinberg::Vst::String128 kVoiceLevelUnits = STR16("db");
    const Steinberg::Vst::String128 kVoicePanUnits = STR16("%");
    const Steinberg::Vst::String128 kUseTransientUnits = STR16("on/off");
    const Steinberg::Vst::String128 kTransientLevelUnits = STR16("db");
    const Steinberg::Vst::String128 kTransientTypeUnits = STR16("1-12");
    const Steinberg::Vst::String128 kUseOscillatorUnits = STR16("on/off");
    const Steinberg::Vst::String128 kOscillatorLevelUnits = STR16("db");
    const Steinberg::Vst::String128 kWaveshapeUnits = STR16("%");
    const Steinberg::Vst::String128 kUseSweepUnits = STR16("on/off");
    const Steinberg::Vst::String128 kSweepShapeUnits = STR16("1-5");         // linear, exponential, logarithmic, sinusoidal, sigmoid
    const Steinberg::Vst::String128 kSweepTimeUnits = STR16("ms");
    const Steinberg::Vst::String128 kUseNoiseUnits = STR16("on/off");
    const Steinberg::Vst::String128 kNoiseLevelUnits = STR16("db");
    const Steinberg::Vst::String128 kNoiseTypeUnits = STR16("on/off");          // white or filtered
    const Steinberg::Vst::String128 kFilteredNoiseColorUnits = STR16("%"); // pink or brown
    const Steinberg::Vst::String128 kUseFilterUnits = STR16("on/off");
    const Steinberg::Vst::String128 kFilterMixUnits = STR16("%");
    const Steinberg::Vst::String128 kFilterTypeUnits = STR16("1-30");
    const Steinberg::Vst::String128 kFilterCutoffUnits = STR16("Hz");
    const Steinberg::Vst::String128 kFilterResonanceUnits = STR16("%");
    const Steinberg::Vst::String128 kUseFilterEnvelopeUnits = STR16("on/off");
    const Steinberg::Vst::String128 kFilterEnvelopeTypeUnits = STR16("1-5");
    const Steinberg::Vst::String128 kVolumeEnvelopeTypeUnits = STR16("1-5");
    const Steinberg::Vst::String128 kAttackTimeUnits = STR16("ms");
    const Steinberg::Vst::String128 kDecayTimeUnits = STR16("ms");
    const Steinberg::Vst::String128 kSustainLevelUnits = STR16("%");
    const Steinberg::Vst::String128 kReleaseTimeUnits = STR16("s");
}
class Controller : public EditController {
public:
	Controller();
    ~Controller();
    static FUnknown* createInstance (void*) { return (IEditController*)new Controller(); }
	static const FUID cid;
	//------------------------------------------------------------------------
    // EditController overrides
    //------------------------------------------------------------------------
    tresult PLUGIN_API initialize(FUnknown* context) SMTG_OVERRIDE;
    tresult PLUGIN_API terminate() SMTG_OVERRIDE;
    tresult PLUGIN_API setState(IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API getState(IBStream* state) SMTG_OVERRIDE;
    tresult PLUGIN_API setComponentState(IBStream* state) SMTG_OVERRIDE;
    int32 PLUGIN_API getParameterCount() SMTG_OVERRIDE;
    tresult PLUGIN_API getParameterInfo(int32 paramIndex, ParameterInfo& info) SMTG_OVERRIDE;
    tresult PLUGIN_API getParamStringByValue(ParamID id, ParamValue valueNormalized, String128 string) SMTG_OVERRIDE;
    tresult PLUGIN_API getParamValueByString(ParamID id, TChar* string, ParamValue& valueNormalized) SMTG_OVERRIDE;
    //------------------------------------------------------------------------
    // Inline helper methods 
    //------------------------------------------------------------------------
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
    //------------------------------------------------------------------------
    // Units support
    //------------------------------------------------------------------------
    int32 PLUGIN_API getUnitCount() { return 1; }
    tresult PLUGIN_API getUnitInfo(int32 unitIndex, UnitInfo& info);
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
    static constexpr FloatType kMaxVolume = 6.0;             // 6dB maximum
};
//------------------------------------------------------------------------
// Inline helper method implementations
//------------------------------------------------------------------------
// Time conversion methods
inline FloatType Controller::normalizedToTime(ParamValue normalized, FloatType minTime, FloatType maxTime) const
{
    // Logarithmic scaling for time parameters (more precision at lower values)
    FloatType logMin = std::log(minTime);
    FloatType logMax = std::log(maxTime);
    return std::exp(logMin + normalized * (logMax - logMin));
}
inline ParamValue Controller::timeToNormalized(FloatType timeValue, FloatType minTime, FloatType maxTime) const
{
    // Inverse logarithmic scaling
    FloatType logMin = std::log(minTime);
    FloatType logMax = std::log(maxTime);
    FloatType logValue = std::log(std::max(minTime, std::min(maxTime, timeValue)));
    return (logValue - logMin) / (logMax - logMin);
}
// Frequency conversion methods
inline FloatType Controller::normalizedToFrequency(ParamValue normalized, FloatType minFrequency, FloatType maxFrequency) const
{
    // Logarithmic scaling for frequency parameters
    FloatType logMin = std::log(minFrequency);
    FloatType logMax = std::log(maxFrequency);
    return std::exp(logMin + normalized * (logMax - logMin));
}
inline ParamValue Controller::frequencyToNormalized(FloatType frequency, FloatType minFrequency, FloatType maxFrequency) const
{
    // Inverse logarithmic scaling for frequency parameters
    FloatType logMin = std::log(minFrequency);
    FloatType logMax = std::log(maxFrequency);
    FloatType logValue = std::log(std::max(minFrequency, std::min(maxFrequency, frequency)));
    return (logValue - logMin) / (logMax - logMin);
}
// Index conversion methods
inline FloatType Controller::normalizedToIndex(ParamValue normalized, FloatType minIndex, FloatType maxIndex) const
{
    return std::abs(normalized * maxIndex);
}
inline ParamValue Controller::indexToNormalized(FloatType indexValue, FloatType minIndex, FloatType maxIndex) const
{
    return (indexValue - minIndex) / (maxIndex - minIndex);
}
// Volume conversion methods using dB scale (-120 to 0 dB)
inline FloatType Controller::normalizedToVolume(ParamValue normalized, FloatType minVolume, FloatType maxVolume) const
{
    // Map normalized [0,1] to dB [-120,6]
    FloatType dB = minVolume + normalized * (maxVolume - minVolume);
    return dB;  // Return the dB value directly
}
inline ParamValue Controller::volumeToNormalized(FloatType volumeValue, FloatType minVolume, FloatType maxVolume) const
{
    // Convert dB to linear scale
    return std::pow(10.0f, volumeValue / 20.0f);
}
// Bool conversion methods
inline FloatType Controller::normalizedToBool(ParamValue normalized) const
{
    return normalized > 0.5 ? 1.0 : 0.0;
}
inline ParamValue Controller::boolToNormalized(FloatType boolValue) const
{
    return boolValue > 0.5 ? 1.0 : 0.0;
}
}}} // namespaces