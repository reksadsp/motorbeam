#include "include/afk_controller.h"

namespace Steinberg {
namespace Vst {
namespace Afk {
//-----------------------------------------------------------------------------
const FUID Controller::cid (0x87654321, 0x87654321, 0x87654321, 0x87654321);

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
Controller::Controller() {}
//------------------------------------------------------------------------
Controller::~Controller() {}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::initialize(FUnknown* context)
{
    tresult result = EditController::initialize(context);
    if (result != kResultOk)
        return result;
    //------------------------------------------------------------------------
    // Add parameters
    //------------------------------------------------------------------------
    // Voice Number Parameter
    auto* voiceNumberParam = new RangeParameter(
        ParameterTags::kVoiceNumberTitle,
        kVoiceNumber,
        ParameterTags::kVoiceNumberUnits,
        0.0,
        1.0,
        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kVoiceNumberShort
    );
    // Voice Select Parameter
    auto* voiceSelectParam = new RangeParameter(
        ParameterTags::kVoiceSelectTitle,
        kVoiceSelect,
        ParameterTags::kVoiceSelectUnits,
        0.0,
        1.0,
        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kVoiceSelectShort
    );
    // Voice Level Parameter
    auto* voiceLevelParam = new RangeParameter(
        ParameterTags::kVoiceLevelTitle,
        kVoiceLevel,
        ParameterTags::kVoiceLevelUnits,
        0.0,
        1.0,
        volumeToNormalized(kDefaultVolume, kMinVolume, kMaxVolume),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kVoiceLevelShort
    );
    // Voice Panning Parameter
    auto* voicePanParam = new RangeParameter(
        ParameterTags::kVoicePanTitle,
        kVoicePan,
        ParameterTags::kVoicePanUnits,
        0.0,
        1.0,
        kDefaultMix,
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kVoicePanShort
    );
    // Use Transient Parameter
    auto* useTransientParam = new RangeParameter(
        ParameterTags::kUseTransientTitle,
        kUseTransient,
        ParameterTags::kUseTransientUnits,
        0.0,
        1.0,
        boolToNormalized(false),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kUseTransientShort
    );
    // Transient Level Parameter
    auto* transientLevelParam = new RangeParameter(
        ParameterTags::kTransientLevelTitle,
        kTransientLevel,
        ParameterTags::kTransientLevelUnits,
        0.0,
        1.0,
        volumeToNormalized(kDefaultVolume, kMinVolume, kMaxVolume),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kTransientLevelShort
    );
    // Transient Type Parameter
    auto* transientTypeParam = new RangeParameter(
        ParameterTags::kTransientTypeTitle,
        kTransientType,
        ParameterTags::kTransientTypeUnits,
        0.0,
        1.0,
        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kTransientTypeShort
    );
    // Use Oscillator Parameter
    auto* useOscillatorParam = new RangeParameter(
        ParameterTags::kUseOscillatorTitle,
        kUseOscillator,
        ParameterTags::kUseOscillatorUnits,
        0.0,
        1.0,
        boolToNormalized(false),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kUseOscillatorShort
    );
    // Oscillator level Parameter
    auto* oscillatorLevelParam = new RangeParameter(
        ParameterTags::kOscillatorLevelTitle,
        kOscillatorLevel,
        ParameterTags::kOscillatorLevelUnits,
        0.0,
        1.0,
        volumeToNormalized(kDefaultVolume, kMinVolume, kMaxVolume),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kOscillatorLevelShort
    );
    // Waveshape Parameter
    auto* waveshapeParam = new RangeParameter(
        ParameterTags::kWaveshapeTitle,
        kWaveshape,
        ParameterTags::kWaveshapeUnits,
        0.0,
        1.0,
        kDefaultMix,
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kWaveshapeShort
    );
    // Use Sweep Parameter
    auto* useSweepParam = new RangeParameter(
        ParameterTags::kUseSweepTitle,
        kUseSweep,
        ParameterTags::kUseSweepUnits,
        0.0,
        1.0,
        boolToNormalized(false),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kUseSweepShort
    );
    // Sweep Shape Parameter
    auto* sweepShapeParam = new RangeParameter(
        ParameterTags::kSweepShapeTitle,
        kSweepShape,
        ParameterTags::kSweepShapeUnits,
        0.0,
        1.0,
        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kSweepShapeShort
    );
    // Sweep Time Parameter
    auto* sweepTimeParam = new RangeParameter(
        ParameterTags::kSweepTimeTitle,
        kSweepTime,
        ParameterTags::kSweepTimeUnits,
        0.0,
        1.0,
        timeToNormalized(kDefaultTimeValue, kMinTimeValue, kMaxTimeValue),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kSweepTimeShort
    );
    // Use Noise Parameter
    auto* useNoiseParam = new RangeParameter(
        ParameterTags::kUseNoiseTitle,
        kUseNoise,
        ParameterTags::kUseNoiseUnits,
        0.0,
        1.0,
        boolToNormalized(false),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kUseNoiseShort
    );
    // Noise Level Parameter
    auto* noiseLevelParam = new RangeParameter(
        ParameterTags::kNoiseLevelTitle,
        kNoiseLevel,
        ParameterTags::kNoiseLevelUnits,
        0.0,
        1.0,
        volumeToNormalized(kDefaultVolume, kMinVolume, kMaxVolume),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kNoiseLevelShort
    );
    // Noise Type Parameter
    auto* noiseTypeParam = new RangeParameter(
        ParameterTags::kNoiseTypeTitle,
        kNoiseType,
        ParameterTags::kNoiseTypeUnits,
        0.0,
        1.0,
        boolToNormalized(false),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kNoiseTypeShort
    );
    // Filtered Noise Color Parameter
    auto* filteredNoiseColorParam = new RangeParameter(
        ParameterTags::kFilteredNoiseColorTitle,
        kFilteredNoiseColor,
        ParameterTags::kFilteredNoiseColorUnits,
        0.0,
        1.0,
        kDefaultMix,
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kFilteredNoiseColorShort
    );
    // Use Filter Parameter
    auto* useFilterParam = new RangeParameter(
        ParameterTags::kUseFilterTitle,
        kUseFilter,
        ParameterTags::kUseFilterUnits,
        0.0,
        1.0,
        boolToNormalized(false),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kUseFilterShort
    );
    // Filter Mix Parameter
    auto* filterMixParam = new RangeParameter(
        ParameterTags::kFilterMixTitle,
        kFilterMix,
        ParameterTags::kFilterMixUnits,
        0.0,
        1.0,
        kDefaultMix,
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kFilterMixShort
    );
    // Filter Type Parameter
    auto* filterTypeParam = new RangeParameter(
        ParameterTags::kFilterTypeTitle,
        kFilterType,
        ParameterTags::kFilterTypeUnits,
        0.0,
        1.0,
        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kFilterTypeShort
    );
    // Cutoff Parameter
    auto* cutoffParam = new RangeParameter(
        ParameterTags::kFilterCutoffTitle,
        kFilterCutoff,
        ParameterTags::kFilterCutoffUnits,
        0.0,
        1.0,
        frequencyToNormalized(kDefaultCutoff, kMinFrequency, kMaxFrequency),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kFilterCutoffShort
    );
    // Resonance Parameter
    auto* resonanceParam = new RangeParameter(
        ParameterTags::kFilterResonanceTitle,
        kFilterResonance,
        ParameterTags::kFilterResonanceUnits,
        0.0,
        1.0,
        kDefaultResonance,
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kFilterResonanceShort
    ); 
    // Use Filter Envelope Parameter
    auto* useFilterEnvelopeParam = new RangeParameter(
        ParameterTags::kUseFilterEnvelopeTitle,
        kUseFilterEnvelope,
        ParameterTags::kUseFilterEnvelopeUnits,
        0.0,
        1.0,
        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kUseFilterEnvelopeShort
    );
    // Filter Envelope Type Parameter
    auto* filterEnvelopeTypeParam = new RangeParameter(
        ParameterTags::kFilterEnvelopeTypeTitle,
        kFilterEnvelopeType,
        ParameterTags::kFilterEnvelopeTypeUnits,
        0.0,
        1.0,
        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kFilterEnvelopeTypeShort
    );
    // Volume Envelope Type Parameter
    auto* volumeEnvelopeTypeParam = new RangeParameter(
        ParameterTags::kVolumeEnvelopeTypeTitle,
        kVolumeEnvelopeType,
        ParameterTags::kVolumeEnvelopeTypeUnits,
        0.0,
        1.0,
        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kVolumeEnvelopeTypeShort
    );
    // Attack Time Parameter
    auto* attackParam = new RangeParameter(
        ParameterTags::kAttackTimeTitle,
        kAttackTime,
        ParameterTags::kAttackTimeUnits,
        0.0,
        1.0,
        timeToNormalized(kDefaultTimeValue, kMinTimeValue, kMaxTimeValue),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kAttackTimeShort
    );
    // Decay Time Parameter
    auto* decayParam = new RangeParameter(
        ParameterTags::kDecayTimeTitle,
        kDecayTime,
        ParameterTags::kDecayTimeUnits,
        0.0,
        1.0,
        timeToNormalized(kDefaultTimeValue, kMinTimeValue, kMaxTimeValue),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kDecayTimeShort
    );
    // Release Time Parameter
    auto* releaseParam = new RangeParameter(
        ParameterTags::kReleaseTimeTitle,
        kReleaseTime,
        ParameterTags::kReleaseTimeUnits,
        0.0,
        1.0,
        timeToNormalized(kDefaultTimeValue, kMinTimeValue, kMaxReleaseTime),
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kReleaseTimeShort
    );
    // Sustain Level Parameter
    auto* sustainParam = new RangeParameter(
        ParameterTags::kSustainLevelTitle,
        kSustainLevel,
        ParameterTags::kSustainLevelUnits,
        0.0,
        1.0,
        kDefaultMix,
        0,
        ParameterInfo::kCanAutomate,
        kRootUnitId,
        ParameterTags::kSustainLevelShort
    );
    parameters.addParameter(voiceNumberParam);
    parameters.addParameter(voiceSelectParam);
    parameters.addParameter(voiceLevelParam);
    parameters.addParameter(voicePanParam);
    parameters.addParameter(useTransientParam);
    parameters.addParameter(transientLevelParam);
    parameters.addParameter(transientTypeParam);
    parameters.addParameter(useOscillatorParam);
    parameters.addParameter(oscillatorLevelParam);
    parameters.addParameter(waveshapeParam);
    parameters.addParameter(useSweepParam);
    parameters.addParameter(sweepShapeParam);
    parameters.addParameter(sweepTimeParam);
    parameters.addParameter(useNoiseParam);
    parameters.addParameter(noiseLevelParam);
    parameters.addParameter(noiseTypeParam);
    parameters.addParameter(filteredNoiseColorParam);
    parameters.addParameter(useFilterParam);
    parameters.addParameter(filterMixParam);
    parameters.addParameter(filterTypeParam);
    parameters.addParameter(cutoffParam);
    parameters.addParameter(resonanceParam); 
    parameters.addParameter(useFilterEnvelopeParam);
    parameters.addParameter(filterEnvelopeTypeParam);  
    parameters.addParameter(volumeEnvelopeTypeParam);
    parameters.addParameter(attackParam); 
    parameters.addParameter(decayParam);
    parameters.addParameter(releaseParam);
    parameters.addParameter(sustainParam);
    return result;
}

//------------------------------------------------------------------------
tresult PLUGIN_API Controller::terminate()
{
    return EditController::terminate();
}

//------------------------------------------------------------------------
tresult PLUGIN_API Controller::setState(IBStream* state)
{
    if (!state) return kResultFalse;
    return kResultTrue;
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getState(IBStream* state)
{
    if (!state) return kResultFalse;
    // Save current parameter values
    FloatType voiceNumber =        getParamNormalized(kVoiceNumber);
    FloatType voiceSelect =        getParamNormalized(kVoiceSelect);
    FloatType voiceLevel =         getParamNormalized(kVoiceLevel);
    FloatType voicePan =           getParamNormalized(kVoicePan);
    FloatType useTransient =       getParamNormalized(kUseTransient);
    FloatType transientLevel =     getParamNormalized(kTransientLevel);
    FloatType transientType =      getParamNormalized(kTransientType);
    FloatType useOscillator =      getParamNormalized(kUseOscillator);
    FloatType oscillatorLevel =    getParamNormalized(kOscillatorLevel);
    FloatType waveshape =          getParamNormalized(kWaveshape);
    FloatType useSweep =           getParamNormalized(kUseSweep);
    FloatType sweepShape =         getParamNormalized(kSweepShape);
    FloatType sweepTime =          getParamNormalized(kSweepTime);
    FloatType useNoise =           getParamNormalized(kUseNoise);
    FloatType noiseLevel =         getParamNormalized(kNoiseLevel);
    FloatType noiseType =          getParamNormalized(kNoiseType);
    FloatType filteredNoiseColor = getParamNormalized(kFilteredNoiseColor);
    FloatType useFilter =          getParamNormalized(kUseFilter);
    FloatType filterMix =          getParamNormalized(kFilterMix);
    FloatType filterType =         getParamNormalized(kFilterType);
    FloatType filterCutoff =       getParamNormalized(kFilterCutoff);
    FloatType filterResonance =    getParamNormalized(kFilterResonance);
    FloatType useFilterEnvelope =  getParamNormalized(kUseFilterEnvelope);
    FloatType filterEnvelopeType = getParamNormalized(kFilterEnvelopeType);
    FloatType volumeEnvelopeType = getParamNormalized(kVolumeEnvelopeType);
    FloatType attack =             normalizedToTime(getParamNormalized(kAttackTime), kMinTimeValue, kMaxTimeValue);
    FloatType decay =              normalizedToTime(getParamNormalized(kDecayTime), kMinTimeValue, kMaxTimeValue);
    FloatType release =            normalizedToTime(getParamNormalized(kReleaseTime), kMinTimeValue, kMaxReleaseTime);
    FloatType sustain =            getParamNormalized(kSustainLevel);

    IBStreamer streamer(state, kLittleEndian);
    streamer.writeFloat(voiceNumber);
    streamer.writeFloat(voiceSelect);
    streamer.writeFloat(voiceLevel);
    streamer.writeFloat(voicePan);
    streamer.writeFloat(useTransient);
    streamer.writeFloat(transientLevel);
    streamer.writeFloat(transientType);
    streamer.writeFloat(useOscillator);
    streamer.writeFloat(oscillatorLevel);
    streamer.writeFloat(waveshape);
    streamer.writeFloat(useSweep);
    streamer.writeFloat(sweepShape);
    streamer.writeFloat(sweepTime);
    streamer.writeFloat(useNoise);
    streamer.writeFloat(noiseLevel);
    streamer.writeFloat(noiseType);
    streamer.writeFloat(filteredNoiseColor);
    streamer.writeFloat(useFilter);
    streamer.writeFloat(filterMix);
    streamer.writeFloat(filterType);
    streamer.writeFloat(filterCutoff);
    streamer.writeFloat(filterResonance);
    streamer.writeFloat(useFilterEnvelope);
    streamer.writeFloat(filterEnvelopeType);
    streamer.writeFloat(volumeEnvelopeType);
    streamer.writeFloat(attack);
    streamer.writeFloat(decay);
    streamer.writeFloat(sustain);
    streamer.writeFloat(release);
    return kResultTrue;
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::setComponentState(IBStream* state)
{
    if (!state) return kResultFalse;
    // Read processor state and sync parameters
    IBStreamer streamer(state, kLittleEndian);
    FloatType savedUseTransient =       boolToNormalized(false);
    FloatType savedUseOscillator =      boolToNormalized(false);
    FloatType savedUseSweep =           boolToNormalized(false);
    FloatType savedUseNoise =           boolToNormalized(false);
    FloatType savedNoiseType =          boolToNormalized(false);
    FloatType savedUseFilter =          boolToNormalized(false);
    FloatType savedUseFilterEnvelope =  boolToNormalized(false);
    FloatType savedVoiceNumber =        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex);
    FloatType savedVoiceSelect =        indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex);
    FloatType savedTransientType =      indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex);
    FloatType savedSweepShape =         indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex);
    FloatType savedFilterEnvelopeType = indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex);
    FloatType savedVolumeEnvelopeType = indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex);
    FloatType savedFilterType =         indexToNormalized(kDefaultIndex, kMinIndex, kMaxIndex);
    FloatType savedFilterCutoff =       frequencyToNormalized(kDefaultCutoff, kMinFrequency, kMaxFrequency);
    FloatType savedOscillatorLevel =    volumeToNormalized(kDefaultVolume, kMinVolume, kMaxVolume);
    FloatType savedNoiseLevel =         volumeToNormalized(kDefaultVolume, kMinVolume, kMaxVolume);
    FloatType savedVoiceLevel =         volumeToNormalized(kDefaultVolume, kMinVolume, kMaxVolume);
    FloatType savedTransientLevel =     volumeToNormalized(kDefaultVolume, kMinVolume, kMaxVolume);
    FloatType savedSweepTime =          timeToNormalized(kDefaultTimeValue, kMinTimeValue, kMaxTimeValue);
    FloatType savedAttack =             timeToNormalized(kDefaultTimeValue, kMinTimeValue, kMaxTimeValue);
    FloatType savedDecay =              timeToNormalized(kDefaultTimeValue, kMinTimeValue, kMaxTimeValue);
    FloatType savedRelease =            timeToNormalized(kDefaultTimeValue, kMinTimeValue, kMaxReleaseTime);
    FloatType savedVoicePan =           kDefaultMix;
    FloatType savedWaveshape =          kDefaultMix;
    FloatType savedFilteredNoiseColor = kDefaultMix;
    FloatType savedFilterMix =          kDefaultMix;
    FloatType savedSustain =            kDefaultMix;
    FloatType savedFilterResonance =    kDefaultResonance;

    if (streamer.readDouble(savedVoiceNumber) &&
        streamer.readDouble(savedVoiceSelect) &&
        streamer.readDouble(savedVoiceLevel) &&
        streamer.readDouble(savedVoicePan) &&
        streamer.readDouble(savedUseTransient) &&
        streamer.readDouble(savedTransientLevel) &&
        streamer.readDouble(savedTransientType) &&
        streamer.readDouble(savedUseOscillator) &&
        streamer.readDouble(savedOscillatorLevel) &&
        streamer.readDouble(savedWaveshape) &&
        streamer.readDouble(savedUseSweep) &&
        streamer.readDouble(savedSweepShape) &&
        streamer.readDouble(savedSweepTime) &&
        streamer.readDouble(savedUseNoise) &&
        streamer.readDouble(savedNoiseLevel) &&
        streamer.readDouble(savedNoiseType) &&
        streamer.readDouble(savedFilteredNoiseColor) &&
        streamer.readDouble(savedUseFilter) &&
        streamer.readDouble(savedFilterMix) &&
        streamer.readDouble(savedFilterType) &&
        streamer.readDouble(savedFilterCutoff) &&
        streamer.readDouble(savedFilterResonance) &&
        streamer.readDouble(savedUseFilterEnvelope) &&
        streamer.readDouble(savedFilterEnvelopeType) &&
        streamer.readDouble(savedVolumeEnvelopeType) &&
        streamer.readDouble(savedAttack) &&
        streamer.readDouble(savedDecay) &&
        streamer.readDouble(savedSustain) &&
        streamer.readDouble(savedRelease))
    {
        // Update controller parameters to match processor state
        setParamNormalized(kVoiceNumber, savedVoiceNumber);
        setParamNormalized(kVoiceSelect, savedVoiceSelect);
        setParamNormalized(kVoiceLevel, savedVoiceLevel);
        setParamNormalized(kVoicePan, savedVoicePan);
        setParamNormalized(kUseTransient, savedUseTransient);
        setParamNormalized(kTransientLevel, savedTransientLevel);
        setParamNormalized(kTransientType, savedTransientType);
        setParamNormalized(kUseOscillator, savedUseOscillator);
        setParamNormalized(kOscillatorLevel, savedOscillatorLevel);
        setParamNormalized(kWaveshape, savedWaveshape);
        setParamNormalized(kUseSweep, savedUseSweep);
        setParamNormalized(kSweepShape, savedSweepShape);
        setParamNormalized(kSweepTime, savedSweepTime);
        setParamNormalized(kUseNoise, savedUseNoise);
        setParamNormalized(kNoiseLevel, savedNoiseLevel);
        setParamNormalized(kNoiseType, savedNoiseType);
        setParamNormalized(kFilteredNoiseColor, savedFilteredNoiseColor);
        setParamNormalized(kUseFilter, savedUseFilter);
        setParamNormalized(kFilterMix, savedFilterMix);
        setParamNormalized(kFilterType, savedFilterType);
        setParamNormalized(kFilterCutoff, savedFilterCutoff);
        setParamNormalized(kFilterResonance, savedFilterResonance);
        setParamNormalized(kUseFilterEnvelope, savedUseFilterEnvelope);
        setParamNormalized(kFilterEnvelopeType, savedFilterEnvelopeType);
        setParamNormalized(kVolumeEnvelopeType, savedVolumeEnvelopeType);
        setParamNormalized(kAttackTime,   savedAttack);
        setParamNormalized(kDecayTime,    savedDecay);
        setParamNormalized(kSustainLevel, savedSustain);
        setParamNormalized(kReleaseTime,  savedRelease);
    }
    return kResultTrue;
}
//------------------------------------------------------------------------
int32 PLUGIN_API Controller::getParameterCount()
{
    return kNumParameters;
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getParameterInfo(int32 paramIndex, ParameterInfo& info)
{
    switch (paramIndex)
    {
        case kVoiceNumber:
        case kVoiceSelect:
        case kVoiceLevel:
        case kVoicePan:
        case kUseTransient:
        case kTransientLevel:
        case kTransientType:
        case kUseOscillator:
        case kOscillatorLevel:
        case kWaveshape:
        case kUseSweep:
        case kSweepShape:
        case kSweepTime:
        case kUseNoise:
        case kNoiseLevel:
        case kNoiseType:
        case kFilteredNoiseColor:
        case kUseFilter:
        case kFilterMix:
        case kFilterType:
        case kFilterCutoff:
        case kFilterResonance:
        case kUseFilterEnvelope:
        case kFilterEnvelopeType:
        case kVolumeEnvelopeType:
        case kAttackTime:
        case kDecayTime:
        case kSustainLevel:
        case kReleaseTime:
            return EditController::getParameterInfo(paramIndex, info);
        default:
            return kResultFalse;
    }
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getParamStringByValue(ParamID id, ParamValue valueNormalized, String128 string)
{
    Steinberg::UString ustr(string, 128);
    switch (id)
    {
        case kTransientType:
        case kSweepShape:
        case kFilterType:
        case kVolumeEnvelopeType:
        case kFilterEnvelopeType:
        {
            ustr.printFloat(normalizedToIndex(valueNormalized, kMinIndex, kMaxIndex), 1);
            return kResultTrue;
        }
        case kSweepTime:
        case kAttackTime:
        case kDecayTime:
        case kReleaseTime:
        {
            double timeValue = normalizedToTime(valueNormalized, kMinTimeValue, kMaxTimeValue);
            ustr.printFloat(timeValue * 1000.0, 1);
            return kResultTrue;
        }
        case kVoicePan:
        case kWaveshape:
        case kFilteredNoiseColor:
        case kFilterMix:
        case kSustainLevel:
        {
            ustr.printFloat(valueNormalized * 100.0, 1);
            return kResultTrue;
        }
        case kUseTransient:
        case kUseOscillator:
        case kUseSweep:
        case kUseNoise:
        case kNoiseType:
        case kUseFilter:
        case kUseFilterEnvelope:
        {
            ustr.printFloat(normalizedToBool(valueNormalized), 1);
            return kResultTrue;
        }
        case kVoiceLevel:
        case kOscillatorLevel:
        case kTransientLevel:
        case kNoiseLevel:
        {
            ustr.printFloat(normalizedToVolume(valueNormalized, kMinVolume, kMaxVolume), 1);
            return kResultTrue;
        }
        case kFilterCutoff:
        { 
            double frequencyValue = normalizedToFrequency(valueNormalized, kMinFrequency, kMaxFrequency);
            ustr.printFloat(frequencyValue, 1);
            return kResultTrue;
        }
        case kFilterResonance:
        {
            ustr.printFloat(valueNormalized * 0.707, 1);
            ustr.append(STR16(" Q"));
            return kResultTrue;
        }
    }
    
    return EditController::getParamStringByValue(id, valueNormalized, string);
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getParamValueByString(ParamID id, TChar* string, ParamValue& valueNormalized)
{
    switch (id)
    {
        case kVoiceNumber:
        case kVoiceSelect:
        case kTransientType:
        case kSweepShape:
        case kFilterType:
        case kVolumeEnvelopeType:
        case kFilterEnvelopeType:
        {
            Steinberg::ConstString wrapper(string, -1);
            double value;
            if (wrapper.scanFloat(value))
            {
                valueNormalized = indexToNormalized(value, kMinIndex, kMaxIndex);
                return kResultTrue;
            }
            break;
        }
        case kSweepTime:
        case kAttackTime:
        case kDecayTime:
        case kReleaseTime:
        {
            Steinberg::ConstString wrapper(string, -1);
            double value;
            if (wrapper.scanFloat(value))
            {
                valueNormalized = timeToNormalized(value, kMinTimeValue, kMaxTimeValue);
                return kResultTrue;
            }
            break;
        }
        case kUseTransient:
        case kUseOscillator:
        case kUseSweep:
        case kUseNoise:
        case kNoiseType:
        case kUseFilter:
        case kUseFilterEnvelope:
        {
            Steinberg::ConstString wrapper(string, -1);
            double value;
            if (wrapper.scanFloat(value))
            {
                valueNormalized = boolToNormalized(value);
                return kResultTrue;
            }
            break;
        }
        case kVoiceLevel:
        case kOscillatorLevel:
        case kTransientLevel:
        case kNoiseLevel:
        {
            Steinberg::ConstString wrapper(string, -1);
            double value;
            if (wrapper.scanFloat(value))
            {
                valueNormalized = volumeToNormalized(value, kMinVolume, kMaxVolume);
                return kResultTrue;
            }
            break;
        }
        case kFilterCutoff:
        {
            Steinberg::ConstString wrapper(string, -1);
            double value;
            if (wrapper.scanFloat(value))
            {
                valueNormalized = frequencyToNormalized(value, kMinFrequency, kMaxFrequency);
                return kResultTrue;
            }
            break;
        }
        case kVoicePan:
        case kWaveshape:
        case kFilteredNoiseColor:
        case kFilterMix:
        case kFilterResonance:
        case kSustainLevel:
        {
            Steinberg::ConstString wrapper(string, -1);
            double value;
            if (wrapper.scanFloat(value))
            {
                // Handle percentage input
                if (wrapper.findNext(0, Steinberg::ConstString(STR16("%"))) >= 0)
                    value = value / 100.0;
                
                valueNormalized = std::max(0.0, std::min(1.0, value));
                return kResultTrue;
            }
            break;
        }
    }
    return EditController::getParamValueByString(id, string, valueNormalized);
}
//------------------------------------------------------------------------
tresult PLUGIN_API Controller::getUnitInfo(int32 unitIndex, UnitInfo& info)
{
    if (unitIndex == 0)
    {
        info.id = kRootUnitId;
        info.parentUnitId = kNoParentUnitId;
        Steinberg::UString(info.name, 128).fromAscii("ADSR");
        info.programListId = kNoProgramListId;
        return kResultTrue;
    }
    return kResultFalse;
}
}}} // namespaces