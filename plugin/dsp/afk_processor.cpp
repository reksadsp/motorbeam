#include <cstring> // for memcpy
#include "include/afk_processor.h"
#define DEBUG 1

#ifdef ESP_PLATFORM
    #include <stdio.h>
    #include "esp_log.h"
    #include "esp_system.h"
    #include "esp_plugin.h"
#else
    #include "base/source/fstreamer.h"
    #include "pluginterfaces/vst/ivstevents.h"
    #include "pluginterfaces/vst/ivstparameterchanges.h"
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
    const FUID Processor::cid (0x12345678, 0x12345678, 0x12345678, 0x12345678);
#endif

bool Processor::embedded = false;

Processor::Processor() {
    // Initialize all top-level components with nullptr
    fL = nullptr;
    fR = nullptr;
    engine = nullptr;
    for (int i = 0; i < MAX_CHANNELS; i++) {
        voice[i] = nullptr;
    }
    mixer = nullptr; 
    for (int i = 0; i < MAX_CHANNELS; i++) {
        channel[i] = nullptr;
    }
    // Create top-level components
    engine = std::make_unique<VoiceManager<SampleType>>();
    mixer = std::make_unique<Mixer<SampleType>>(); 
    if (!embedded) {
        fL = new AudioFilter(); 
        fR = new AudioFilter();
    }
}
//-----------------------------------------------------------------------------
tresult PLUGIN_API Processor::initialize (FUnknown* context)
{
	tresult result = AudioEffect::initialize (context);
	if (result == kResultTrue)
	{
		addAudioOutput (STR16 ("Audio Output"), SpeakerArr::kStereo);
		addEventInput (STR16 ("Event Input"), 1);
	}
    // Initialize voices
    if (engine) {
        engine->initialize(currentSampleRate, currentFrequency);
        for (int i = 0; i < MAX_CHANNELS; i++) {
            voice[i] = engine->allocateVoice();
            if (voice[i]) {
                voice[i]->initialize(currentSampleRate, currentFrequency); // Initialize with current frequency
                voice[i]->isActive = false;
            }
        }
    }
    // Initialize mixer
    if (mixer) {
        // Initialize mixer channels properly
        for (int i = 0; i < MAX_CHANNELS; i++) {
            channel[i] = mixer->allocateChannel();
            if (channel[i]) {
                channel[i]->isActive = false;
            }
        }
    }
    // Initialize filters
    if (!embedded) {
        if (fL && fR) {
            // Set default filter parameters
            fAlgo = filterAlgorithm::kLPF1;  // Default to LPF1
            fParams.fc = 1000.0;  // Default cutoff
            fParams.Q = 0.707;    // Default resonance
            
            // Reset filters with current sample rate
            fL->reset(currentSampleRate);
            fR->reset(currentSampleRate);
            
            // Set parameters after reset
            fL->setParameters(fParams);
            fR->setParameters(fParams);
        }
    }
	return result;
}
tresult PLUGIN_API Processor::getControllerClassId(TUID classId)
{
    memcpy(classId, Controller::cid, sizeof(TUID));
    #ifdef _DEBUG
        FIDString str;
        Controller::cid.toString(str);
        printf("Processor returning controller ID: %s\n", str);
    #endif
    return kResultTrue;
}
//------------------------------------------------------------------------
tresult PLUGIN_API Processor::terminate()
{
    return AudioEffect::terminate();
}
//------------------------------------------------------------------------
Processor::~Processor ()
{
    if (engine) {
        engine->resetAll();
        for (int i = 0; i < MAX_CHANNELS; i++) {
            if (voice[i]) {
                engine->deallocateVoice(voice[i]);
            }
        }
    }
    if (mixer) {
        for (int i = 0; i < MAX_CHANNELS; i++) {
            if (channel[i]) {
                mixer->deallocateChannel(channel[i]);
            }
        }
    }
    if (!embedded) {
        if (fL) fL->reset(currentSampleRate);
        if (fR) fR->reset(currentSampleRate);
    }
}
//------------------------------------------------------------------------
tresult PLUGIN_API Processor::setActive(TBool state)
{
    currentNote = -1;
    currentVelocity = 0.0f;
    // Plugin activated
    if (state)
    {
        if (engine) engine->resetAll();
        if (!embedded) {
            if (fL) fL->reset(currentSampleRate);
            if (fR) fR->reset(currentSampleRate);
        }
    }
    return AudioEffect::setActive (state);
}
//-----------------------------------------------------------------------------
tresult PLUGIN_API Processor::setupProcessing(ProcessSetup& newSetup)
{
    currentSampleRate = newSetup.sampleRate; 
    if (engine) {
        engine->setupProcessing(currentSampleRate);
    }
    if (!embedded) {
        if (fL) fL->setSampleRate(currentSampleRate);
        if (fR) fR->setSampleRate(currentSampleRate);
        if (fL) fL->setParameters(fParams);
        if (fR) fR->setParameters(fParams);
    }
    return kResultOk;
}
//------------------------------------------------------------------------
tresult PLUGIN_API Processor::canProcessSampleSize(int32 symbolicSampleSize)
{
    if (symbolicSampleSize == kSample32)
        return kResultTrue;
    return kResultFalse;
}
//-----------------------------------------------------------------------------
tresult PLUGIN_API Processor::process (ProcessData& data)
{
    // Safety checks
    if (!data.outputs || !data.outputs[0].channelBuffers16)
        return kResultFalse;
    if (data.numSamples <= 0)
        return kResultTrue; 
    // Process parameter changes
    if (data.inputParameterChanges)
        processParameterChanges(data.inputParameterChanges);
    // Process MIDI events
    if (data.inputEvents)
        processMidiEvents(data.inputEvents);
    // Get audio buffer(s)
    if (data.numOutputs == 0)
        return kResultOk;

    AudioBusBuffers* output = &data.outputs[0];
    // Get number of channels
    uint32_t numOutputChannels = output->numChannels;
    // Get number of samples
    uint32_t sampleFrames = data.numSamples;

    // Audio hook
    if (embedded) {
        if (output->channelBuffers16) {
            const float kOutputGain = 0.3f; // avoid clipping
            // Process each sample in the frame
            for (uint32_t frame = 0; frame < sampleFrames; frame++) {
                    POSTsample[0] = 0.0f;
                    POSTsample[1] = 0.0f;
                    // Pre-mixer processing (per mixer channel)
                    for (int i = 0; i < voiceNumber; i++) {
                        if (voice[i] && voice[i]->isActive) {
                            POSTsample[0] = voice[i]->processAudioSample(currentFrequency);
                            POSTsample[1] = voice[i]->processAudioSample(currentFrequency);
                        } else {
                            POSTsample[0] = SampleType(0.0f);
                            POSTsample[1] = SampleType(0.0f);
                        }
                    }
                    // Convert float [-1.0, 1.0] to int16 PCM with clipping
                    float vL = POSTsample[0];
                    float vR = POSTsample[1];
                    if (vL > 1.0f) vL = 1.0f;
                    if (vL < -1.0f) vL = -1.0f;
                    if (vR > 1.0f) vR = 1.0f;
                    if (vR < -1.0f) vR = -1.0f;
                    int16_t s16L = static_cast<int16_t>(vL * 32767.0f);
                    int16_t s16R = static_cast<int16_t>(vR * 32767.0f);
                    output->channelBuffers16[0][frame] = s16L * kOutputGain;
                    output->channelBuffers16[1][frame] = s16R * kOutputGain;
            }
        }
    } else {
        if (output->channelBuffers32) {
        // Process each sample in the frame
            for (uint32_t frame = 0; frame < sampleFrames; frame++) {
                POSTsample[0] = 0.0f;
                POSTsample[1] = 0.0f;
                // Pre-mixer processing (per mixer channel)
                for (int i = 0; i < voiceNumber; i++) {
                    if (voice[i] && voice[i]->isActive) {
                        PREsample[i] = voice[i]->processAudioSample(currentFrequency);
                    } else {
                        PREsample[i] = SampleType(0.0);
                    }
                }
                mixer->processAudioSample(PREsample, POSTsample);
                // Post-mixer processing (per output channel, here it's stereo)
                if (useFilter && fL && fR) {
                    POSTsample[0] = fL->processAudioSample(POSTsample[0]);
                    POSTsample[1] = fR->processAudioSample(POSTsample[1]);
                }
                output->channelBuffers32[0][frame] = (POSTsample[0]);
                output->channelBuffers32[1][frame] = (POSTsample[1]);
            }
        }
    }
    return kResultTrue;
}

void Processor::setDrumbeamGate(bool gate) {
    if (voice[voiceSelect]) {
        voice[voiceSelect]->isActive = gate;
        voice[voiceSelect]->setGate(gate);
    }
}

bool Processor::getDrumbeamGate () {
    if (voice[voiceSelect]) {
        return voice[voiceSelect]->isActive;
    }
    return false;
}

//------------------------------------------------------------------------
void Processor::processDrumbeamParameterChanges(float position, float force)
{
    float normalizedPosition = position / 76.f;
    float normalizedForce    = force / 127.f;

    printf("position: %f, force: %f\n", normalizedPosition, normalizedForce);
    if (voice[voiceSelect]) { 
        if (voice[voiceSelect]->isActive) {

            voice[voiceSelect]->useOscillator = true;
            voice[voiceSelect]->useSweep = true;
            voice[voiceSelect]->oscillatorLevel = 1;
            voice[voiceSelect]->sweepTime = (1-normalizedForce)*3;
            voice[voiceSelect]->useTransient = true;
            voice[voiceSelect]->transientLevel = normalizedForce;
        }
    }
}

//------------------------------------------------------------------------
void Processor::processMidiEvents(IEventList* eventList)
{
    int32 numEvents = eventList->getEventCount();
    
    for (int32 i = 0; i < numEvents; i++)
    {
        Event event;
        if (eventList->getEvent(i, event) == kResultOk)
        {
            switch (event.type)
            {
                // Monophonic MIDI management
                case Event::kNoteOnEvent:
                {
                    // Note On
                    currentNote = event.noteOn.pitch;
                    currentVelocity = event.noteOn.velocity;
                    // Set parameters based on MIDI note
                    if (currentNote < 0 || currentNote > 127) break;
                    else if (currentNote < 60) {
                        voiceSelect = 0;
                        currentFrequency = 880.0 * pow(2.0, (0 - 60) / 12.0);
                        voice[0]->setGate(true);

                    } else {
                        voiceSelect = 1;
                        currentFrequency = 880.0 * pow(2.0, (80 - 60) / 12.0);
                        voice[1]->setGate(true);
                    }
                   break;
                }
                case Event::kNoteOffEvent:
                {
                    // Note Off
                    if (event.noteOff.pitch == currentNote) {
                        // Release gates
                        for (int i = 0; i < voiceNumber; i++) {
                            if (voice[i] && voice[i]->isActive) {
                                voice[i]->setGate(false);
                            }
                        }
                    }
                    break;
                }
            }
        }
    }
}
//------------------------------------------------------------------------
void Processor::processParameterChanges(IParameterChanges* paramChanges)
{
    int32 numParamsChanged = paramChanges->getParameterCount();
    
    for (int32 i = 0; i < numParamsChanged; i++)
    {
        IParamValueQueue* paramQueue = paramChanges->getParameterData(i);
        if (paramQueue)
        {
            ParamValue value;
            int32 sampleOffset;
            int32 numPoints = paramQueue->getPointCount();
            if (paramQueue->getPoint(numPoints - 1, sampleOffset, value) == kResultTrue)
            {
                switch (paramQueue->getParameterId())
                {
                    case kVoiceNumber:
                        voiceNumber = normalizedToIndex(value, kMinIndex, kMaxIndex);
                        if (engine) engine->setActiveVoiceNumber(voiceNumber);
                        if (mixer) mixer->setActiveChannelNumber(voiceNumber);
                        break;
                    case kVoiceSelect:
                        voiceSelect = value > 0.5 ? 1 : 0;
                        if (mixer) mixer->setChannelSelect(voiceSelect);
                        break;
                    case kVoiceLevel:
                        voiceLevel = normalizedToVolume(value, kMinVolume,kMaxVolume);
                        if (mixer) mixer->setChannelLevel(voiceLevel);
                        break;
                    case kVoicePan:
                        voicePan = value * 200 - 100;
                        if (mixer) mixer->setChannelPan(voicePan);
                        break;
                    case kUseTransient:
                        if (voice[voiceSelect]) voice[voiceSelect]->useTransient = value > 0.5 ? true : false;
                        break;
                    case kTransientLevel:
                        if (voice[voiceSelect]) voice[voiceSelect]->transientLevel = normalizedToVolume(value, kMinVolume,kMaxVolume);
                        break;
                    case kTransientType:
                        if (voice[voiceSelect]) voice[voiceSelect]->transientType = normalizedToIndex(value, 0, 12);
                        break;
                    case kUseOscillator:
                        if (voice[voiceSelect]) voice[voiceSelect]->useOscillator = value > 0.5 ? true : false;
                        break;
                    case kOscillatorLevel:
                        if (voice[voiceSelect]) voice[voiceSelect]->oscillatorLevel = normalizedToVolume(value, kMinVolume,kMaxVolume);
                        break;
                    case kWaveshape:
                        if (voice[voiceSelect]) voice[voiceSelect]->waveshape = value;
                        break;
                    case kUseSweep:
                        if (voice[voiceSelect]) voice[voiceSelect]->useSweep = value > 0.5 ? true : false;
                        break;
                    case kSweepShape:
                        if (voice[voiceSelect]) voice[voiceSelect]->sweepShape = static_cast<Sweep<SampleType>::Shape>((int)normalizedToIndex(value, 0, 5));
                        break;
                    case kSweepTime:
                        if (voice[voiceSelect]) voice[voiceSelect]->sweepTime = normalizedToTime(value, 0.001, 0.5);
                        break;
                    case kUseNoise:
                        if (voice[voiceSelect]) voice[voiceSelect]->useNoise = value > 0.5 ? true : false;
                        break;
                    case kNoiseLevel:
                        if (voice[voiceSelect]) voice[voiceSelect]->noiseLevel = normalizedToVolume(value, kMinVolume, kMaxVolume);
                        break;
                    case kNoiseType:
                        if (voice[voiceSelect]) voice[voiceSelect]->noiseType = value > 0.5 ? true : false;
                        break;
                    case kFilteredNoiseColor:
                        if (voice[voiceSelect]) voice[voiceSelect]->filteredNoiseColor = value;
                        break;
                    case kUseFilter:
                        useFilter = value > 0.5 ? true : false;
                        break;
                    case kFilterMix:
                        filterMix = value;
                        break;
                    case kFilterType:
                        //filterType = getFilterType(value);
                        fAlgo = filterAlgorithm::kLPF1;
                        if (useFilter && fL && fR) {
                            fL->setParameters(fParams);
                            fR->setParameters(fParams);
                        }
                        break;
                    case kFilterCutoff:
                        filterCutoff = normalizedToFrequency(value, kMinFrequency, kMaxFrequency);
                        fParams.fc = filterCutoff + 20;
                        if (useFilter && fL && fR) {
                            fL->setParameters(fParams);
                            fR->setParameters(fParams);
                        }
                        break;
                    case kFilterResonance:
                        filterResonance = value;
                        fParams.Q = filterResonance;
                        if (useFilter && fL && fR) {
                            fL->setParameters(fParams);
                            fR->setParameters(fParams);
                        }
                        break;
                    case kUseFilterEnvelope:
                        useFilterEnvelope = value > 0.5 ? true : false;
                        break;
                    case kFilterEnvelopeType:
                        filterEnvelopeType = normalizedToIndex(value, 0.0, 5.0);
                        break;
                    case kVolumeEnvelopeType:
                        voice[voiceSelect]->volumeEnvelopeType = normalizedToIndex(value, 0.0, 5.0);
                        break;
                    case kAttackTime:
                        attackTime = normalizedToTime(value, 0.001, 5.0);
                        if (voice[voiceSelect]) {
                            voice[voiceSelect]->ar->setAttackTime(attackTime);
                            voice[voiceSelect]->asr->setAttackTime(attackTime);
                            voice[voiceSelect]->adsr->setAttackTime(attackTime);
                        }
                        break;
                    case kDecayTime:
                        decayTime = normalizedToTime(value, 0.001, 5.0);
                        if (voice[voiceSelect]) {
                            voice[voiceSelect]->d->setDecayTime(decayTime);
                            voice[voiceSelect]->dr->setDecayTime(decayTime);
                            voice[voiceSelect]->adsr->setDecayTime(decayTime);
                        }
                        break;
                    case kSustainLevel:
                        sustainLevel = value;
                        if (voice[voiceSelect]) {
                            voice[voiceSelect]->asr->setSustainLevel(sustainLevel);
                            voice[voiceSelect]->adsr->setSustainLevel(sustainLevel);
                        }
                        break;
                    case kReleaseTime:
                        releaseTime = normalizedToTime(value, 0.001, 15.0);
                        if (voice[voiceSelect]) {
                            voice[voiceSelect]->dr->setReleaseTime(releaseTime);
                            voice[voiceSelect]->ar->setReleaseTime(releaseTime);
                            voice[voiceSelect]->asr->setReleaseTime(releaseTime);
                            voice[voiceSelect]->adsr->setReleaseTime(releaseTime);
                        }
                        break;
                    default:
                        break;
                }
            }
        }
    }
}
#ifndef ESP_PLATFORM
//------------------------------------------------------------------------
tresult PLUGIN_API Processor::getState(IBStream* state)
{
    if (!state)
        return kResultFalse;
    IBStreamer streamer(state, kLittleEndian);
    // Save all parameters as normalized values
    if (streamer.writeDouble(indexToNormalized(voiceNumber, kMinIndex, kMaxIndex)) == false)                                      return kResultFalse;
    if (streamer.writeDouble(indexToNormalized(voiceSelect, kMinIndex, kMaxIndex)) == false)                                      return kResultFalse;
    if (streamer.writeDouble(volumeToNormalized(voiceLevel, kMinVolume, kMaxVolume)) == false)                                    return kResultFalse;
    if (streamer.writeDouble(voicePan) == false)                                                                                  return kResultFalse;
    if (streamer.writeDouble(boolToNormalized(useFilter)) == false)                                                               return kResultFalse;
    if (streamer.writeDouble(filterMix) == false)                                                                                 return kResultFalse;
    if (streamer.writeDouble(indexToNormalized(static_cast<int>(filterType), kMinIndex, kMaxIndex)) == false)                     return kResultFalse;
    if (streamer.writeDouble(frequencyToNormalized(filterCutoff, kMinFrequency, kMaxFrequency)) == false)                         return kResultFalse;
    if (streamer.writeDouble(filterResonance) == false)                                                                           return kResultFalse;
    if (streamer.writeDouble(boolToNormalized(useFilterEnvelope)) == false)                                                       return kResultFalse;
    if (streamer.writeDouble(indexToNormalized(filterEnvelopeType, kMinIndex, kMaxIndex)) == false)                               return kResultFalse;
    //--- ---------------------------------------------------------------------
    if (streamer.writeDouble(boolToNormalized(voice[voiceSelect]->useTransient)) == false)                                        return kResultFalse;
    if (streamer.writeDouble(volumeToNormalized(voice[voiceSelect]->transientLevel, kMinVolume, kMaxVolume)) == false)            return kResultFalse;
    if (streamer.writeDouble(indexToNormalized(voice[voiceSelect]->transientType, kMinIndex, kMaxIndex)) == false)                return kResultFalse;
    if (streamer.writeDouble(boolToNormalized(voice[voiceSelect]->useOscillator)) == false)                                       return kResultFalse;
    if (streamer.writeDouble(volumeToNormalized(voice[voiceSelect]->oscillatorLevel, kMinVolume, kMaxVolume)) == false)           return kResultFalse;
    if (streamer.writeDouble(boolToNormalized(voice[voiceSelect]->useSweep)) == false)                                            return kResultFalse;
    if (streamer.writeDouble(indexToNormalized(static_cast<int>(voice[voiceSelect]->sweepShape), kMinIndex, kMaxIndex)) == false) return kResultFalse;
    if (streamer.writeDouble(timeToNormalized(voice[voiceSelect]->sweepTime, kMinTimeValue, kMaxTimeValue)) == false)             return kResultFalse;
    if (streamer.writeDouble(boolToNormalized(voice[voiceSelect]->useNoise)) == false)                                            return kResultFalse;
    if (streamer.writeDouble(volumeToNormalized(voice[voiceSelect]->noiseLevel, kMinVolume, kMaxVolume)) == false)                return kResultFalse;
    if (streamer.writeDouble(indexToNormalized(static_cast<int>(voice[voiceSelect]->noiseType), kMinIndex, kMaxIndex)) == false)  return kResultFalse;
    if (streamer.writeDouble(voice[voiceSelect]->waveshape) == false)                                                             return kResultFalse;
    if (streamer.writeDouble(indexToNormalized(voice[voiceSelect]->volumeEnvelopeType, kMinIndex, kMaxIndex)) == false)           return kResultFalse;
    if (streamer.writeDouble(timeToNormalized(voice[voiceSelect]->attackTime, kMinTimeValue, kMaxTimeValue)) == false)            return kResultFalse;
    if (streamer.writeDouble(timeToNormalized(voice[voiceSelect]->decayTime, kMinTimeValue, kMaxTimeValue)) == false)             return kResultFalse;
    if (streamer.writeDouble(voice[voiceSelect]->sustainLevel) == false)                                                          return kResultFalse;
    if (streamer.writeDouble(timeToNormalized(voice[voiceSelect]->releaseTime, kMinTimeValue, kMaxReleaseTime)) == false)         return kResultFalse;
    return kResultTrue;
}
//------------------------------------------------------------------------
tresult PLUGIN_API Processor::setState(IBStream* state)
{
    if (!state)
        return kResultFalse;
    IBStreamer streamer(state, kLittleEndian);
    // Check proper initialization
    //--- ---------------------------------------------------------------------
    if (!engine)                   return kResultFalse;
    if (!fL)                       return kResultFalse;
    if (!fR)                       return kResultFalse;
    if (!mixer)                    return kResultFalse;
    if (!voice[voiceSelect])       return kResultFalse;
    if (!voice[voiceSelect]->pcm) return kResultFalse;
    if (!voice[voiceSelect]->oscA) return kResultFalse;
    if (!voice[voiceSelect]->oscB) return kResultFalse;
    if (!voice[voiceSelect]->wn)   return kResultFalse;
    if (!voice[voiceSelect]->pn)   return kResultFalse;
    if (!voice[voiceSelect]->bn)   return kResultFalse;
    if (!voice[voiceSelect]->swA)  return kResultFalse;
    if (!voice[voiceSelect]->swB)  return kResultFalse;
    if (!voice[voiceSelect]->ar)   return kResultFalse;
    if (!voice[voiceSelect]->asr)  return kResultFalse;
    if (!voice[voiceSelect]->adsr) return kResultFalse;
    if (!voice[voiceSelect]->d)    return kResultFalse;
    if (!voice[voiceSelect]->dr)   return kResultFalse; 
    // Called when we load a preset or project, the model has to be reloaded
    //--- ---------------------------------------------------------------------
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
    //--- ---------------------------------------------------------------------
    if (streamer.readDouble(savedVoiceNumber) == false)        return kResultFalse;
    if (streamer.readDouble(savedVoiceSelect) == false)        return kResultFalse;
    if (streamer.readDouble(savedVoiceLevel) == false)         return kResultFalse;
    if (streamer.readDouble(savedVoicePan) == false)           return kResultFalse;
    if (streamer.readDouble(savedUseTransient) == false)       return kResultFalse;
    if (streamer.readDouble(savedTransientLevel) == false)     return kResultFalse;
    if (streamer.readDouble(savedTransientType) == false)      return kResultFalse;
    if (streamer.readDouble(savedUseOscillator) == false)      return kResultFalse;
    if (streamer.readDouble(savedOscillatorLevel) == false)    return kResultFalse;
    if (streamer.readDouble(savedWaveshape) == false)          return kResultFalse;
    if (streamer.readDouble(savedUseSweep) == false)           return kResultFalse;
    if (streamer.readDouble(savedSweepShape) == false)         return kResultFalse;
    if (streamer.readDouble(savedSweepTime) == false)          return kResultFalse;
    if (streamer.readDouble(savedUseNoise) == false)           return kResultFalse;
    if (streamer.readDouble(savedNoiseLevel) == false)         return kResultFalse;
    if (streamer.readDouble(savedNoiseType) == false)          return kResultFalse;
    if (streamer.readDouble(savedFilteredNoiseColor) == false) return kResultFalse;
    if (streamer.readDouble(savedUseFilter) == false)          return kResultFalse;
    if (streamer.readDouble(savedFilterMix) == false)          return kResultFalse;
    if (streamer.readDouble(savedFilterType) == false)         return kResultFalse;
    if (streamer.readDouble(savedFilterCutoff) == false)       return kResultFalse;
    if (streamer.readDouble(savedFilterResonance) == false)    return kResultFalse;
    if (streamer.readDouble(savedUseFilterEnvelope) == false)  return kResultFalse;
    if (streamer.readDouble(savedFilterEnvelopeType) == false) return kResultFalse;
    if (streamer.readDouble(savedVolumeEnvelopeType) == false) return kResultFalse;
    if (streamer.readDouble(savedAttack) == false)             return kResultFalse;
    if (streamer.readDouble(savedDecay) == false)              return kResultFalse;
    if (streamer.readDouble(savedRelease) == false)            return kResultFalse;
    if (streamer.readDouble(savedSustain) == false)            return kResultFalse;
    // Update all parameters
    //--- ---------------------------------------------------------------------
    voiceNumber =        normalizedToIndex(savedVoiceNumber, kMinIndex, kMaxIndex);
    voiceSelect =        normalizedToIndex(savedVoiceSelect, kMinIndex, kMaxIndex);
    voicePan =           savedVoicePan;
    voiceLevel =         normalizedToVolume(savedVoiceLevel, kMinVolume, kMaxVolume);
    //--- ---------------------------------------------------------------------
    mixer->setChannelSelect(voiceSelect);
    mixer->setChannelPan(voicePan);
    mixer->setChannelLevel(voiceLevel);
    //--- ---------------------------------------------------------------------
    filterCutoff =       normalizedToFrequency(savedFilterCutoff, kMinFrequency, kMaxFrequency);
    filterMix =          savedFilterMix;
    filterResonance =    savedFilterResonance;
    filterType = static_cast<filterAlgorithm>((int)normalizedToIndex(savedFilterType, 0, 30));
    //--- ---------------------------------------------------------------------
    fAlgo = filterType;
    fParams.fc = filterCutoff + 20;
    fParams.Q = filterResonance;
    fL->setParameters(fParams);
    fR->setParameters(fParams);
    //--- ---------------------------------------------------------------------
    useFilter =          normalizedToBool(savedUseFilter);
    useFilterEnvelope =  normalizedToBool(savedUseFilterEnvelope);
    filterEnvelopeType = normalizedToIndex(savedFilterEnvelopeType, kMinIndex, kMaxIndex);
    //--- ---------------------------------------------------------------------
    voice[voiceSelect]->useTransient =       normalizedToBool(savedUseTransient);
    voice[voiceSelect]->useOscillator =      normalizedToBool(savedUseOscillator);
    voice[voiceSelect]->useSweep =           normalizedToBool(savedUseSweep);
    voice[voiceSelect]->useNoise =           normalizedToBool(savedUseNoise);
    voice[voiceSelect]->transientType =      normalizedToIndex(savedTransientType, kMinIndex, kMaxIndex);
    voice[voiceSelect]->sweepShape =         static_cast<Sweep<SampleType>::Shape>((int)normalizedToIndex(savedSweepShape, kMinIndex, kMaxIndex));
    voice[voiceSelect]->volumeEnvelopeType = normalizedToIndex(savedVolumeEnvelopeType, kMinIndex, kMaxIndex);
    voice[voiceSelect]->filteredNoiseColor = savedFilteredNoiseColor;
    voice[voiceSelect]->waveshape =          savedWaveshape;
    voice[voiceSelect]->sweepTime =          normalizedToTime(savedSweepTime, kMinTimeValue, kMaxTimeValue);
    voice[voiceSelect]->transientLevel =     normalizedToVolume(savedTransientLevel, kMinVolume, kMaxVolume);
    voice[voiceSelect]->oscillatorLevel =    normalizedToVolume(savedOscillatorLevel, kMinVolume, kMaxVolume);
    voice[voiceSelect]->noiseLevel =         normalizedToVolume(savedNoiseLevel, kMinVolume, kMaxVolume);
    voice[voiceSelect]->attackTime =         normalizedToTime(savedAttack, kMinTimeValue, kMaxTimeValue);
    voice[voiceSelect]->decayTime =          normalizedToTime(savedDecay, kMinTimeValue, kMaxTimeValue);
    voice[voiceSelect]->releaseTime =        normalizedToTime(savedRelease, kMinTimeValue, kMaxReleaseTime);
    voice[voiceSelect]->sustainLevel =       savedSustain;
    return kResultOk;
}
    }}} // Namespaces
#endif