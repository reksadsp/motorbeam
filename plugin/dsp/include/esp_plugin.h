#pragma once

#include "afk_types.h"
#include <memory>

#include "freertos/FreeRTOS.h"
#include <freertos/task.h>

#define UAC_TASK_PRIORITY  5
#define DSP_TASK_PRIORITY  6

#define tresult esp_err_t
#define ParamValue float
#define PLUGIN_API
#define SMTG_OVERRIDE
#define TBool bool
typedef uint8_t TUID[16];  // 16-byte GUID
#define FUID TUID
#define STR16(x) x
#define int32 int32_t
#define int64 int64_t
#define kLittleEndian 0
#define kResultOk ESP_OK
#define kResultTrue ESP_OK
#define kResultFalse ESP_FAIL
#define FUnknown void
#define IAudioProcessor void
#define IBStream void
#define IBStreamer IBStreamer
//#define filterAlgorithm void


//------------------------------------------------------------------------
// Parameter Values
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
// Parameter Changes Structs
//------------------------------------------------------------------------
struct Event {
    enum Type {
        kNoteOnEvent,
        kNoteOffEvent
    } type;
    union {
        struct {
            int16_t pitch;
            int16_t velocity;
        } noteOn;
        struct {
            int16_t pitch;
            int16_t velocity;
        } noteOff;
    };
};
class IParamValueQueue {
    public:
        int32_t getParameterCount() { return 0; }
        void* getParameterData(int32_t index) { return nullptr; }
        bool getPoint(int32_t index, int32_t sampleOffset, ParamValue& value) { return true; }
        int32_t getPointCount() { return 0; }
        int32_t getParameterId() { return 0; }
    };
class IParameterChanges {
public:
    int32_t getParameterCount() { return 0; }
    IParamValueQueue* getParameterData(int32_t index) { return nullptr; }
};
class IEventList {
public:
    int32_t getEventCount() { return 0; }
    tresult getEvent(int32_t index, Event& event) { return kResultOk; }
};
//------------------------------------------------------------------------
// Audio Structs 
//------------------------------------------------------------------------
#define NUM_BUFFERS 4
#define BUFFER_SIZE 256
// Processing buffers of an audio bus
struct AudioBusBuffers
{
    AudioBusBuffers () : numChannels (0), channelBuffers32 (nullptr) {}
    int32_t numChannels;		            ///< number of audio channels in bus
    union {
        FloatType** channelBuffersF;	    ///< sample buffers to process with floating precision
        Sample32_t** channelBuffers32;	    ///< sample buffers to process with 32-bit precision
        int16_t** channelBuffers16;	    ///< sample buffers to process with 16-bit precision
        Sample8_t** channelBuffers8;	    ///< sample buffers to process with 8-bit precision
    };
};
// Any data needed in audio processing
struct ProcessData
{
    ProcessData ()
    : numSamples (0)
    , numInputs (0)
    , numOutputs (0)
    , inputs (nullptr)
    , outputs (nullptr)
    , inputParameterChanges (nullptr)
    , inputEvents (nullptr)
    {
    }
    int32_t numSamples;                ///< number of samples to process
    int32_t numInputs;                 ///< number of audio input busses
    int32_t numOutputs;                ///< number of audio output busses
    AudioBusBuffers* inputs;           ///< buffers of input busses
    AudioBusBuffers* outputs;          ///< buffers of output busses
    IParameterChanges* inputParameterChanges;  ///< parameter changes to process
    IEventList* inputEvents;
};
struct ProcessSetup
{
    int32_t maxSamplesPerBlock;	    ///< maximum number of samples per audio block
    FloatType sampleRate;		    ///< sample rate
};
struct BusInfo {
    char name[64];
    int32_t channelCount;
};
enum BusType {
    kAudio,
    kEvent
};
struct SpeakerArr {
    enum {
        kStereo = 1
    };
};
enum SymbolicSampleSize {
    kSample32,
    kSample64
};
typedef struct {
    std::unique_ptr<ProcessSetup> setup;
    ProcessData* write_data;
    ProcessData* read_data;
    volatile uint32_t write_pos;
    volatile uint32_t read_pos;
    uint32_t size;
    uint32_t mask; // size - 1, assuming power of 2
} process_buffer_t;

extern process_buffer_t process_buffer;
extern TaskHandle_t processor_task_handle;
//------------------------------------------------------------------------
// Dummy Classes
//------------------------------------------------------------------------
class IBStreamer {
public:
    IBStreamer(void* stream, int endian) {}
    bool readFloat(float& value) { return true; }
    bool writeFloat(float value) { return true; }
};
class Controller {
public:
    static FUID cid;
};
inline int setControllerClass(FUID cid) { return kResultOk; }
class AudioEffect {
public:
    AudioEffect() {}
    ~AudioEffect() = default; 

    tresult PLUGIN_API initialize(void* context) { return kResultOk; }
    tresult PLUGIN_API setupProcessing(ProcessSetup& setup) { return kResultOk; }
    tresult PLUGIN_API terminate() { return kResultOk; }
    tresult PLUGIN_API process(ProcessData& data) { return kResultOk; }
    tresult PLUGIN_API noteOn(int note, FloatType velocity) { return kResultOk; }
    tresult PLUGIN_API noteOff(int note, FloatType velocity) { return kResultOk; }
    tresult PLUGIN_API setActive(TBool state) { return kResultOk; }
    tresult PLUGIN_API setState(void* state) { return kResultOk; }
    tresult PLUGIN_API getState(void* state) { return kResultOk; }
    tresult PLUGIN_API processParameterChanges(IParameterChanges* paramChanges) { return kResultOk; }
    tresult PLUGIN_API processMidiEvents(IEventList* eventList) { return kResultOk; }

    tresult addAudioOutput(const char* name, int32_t channels) { return kResultOk; }
    tresult addEventInput(const char* name, int32_t channels) { return kResultOk; }
    tresult canProcessSampleSize(int32_t symbolicSampleSize) { return kResultOk; }
};
