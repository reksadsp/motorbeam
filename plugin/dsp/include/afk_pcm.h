#pragma once

#define MAX_PLAYERS 16
#define MAX_SAMPLES 2048
#define MAX_TRANSIENTS 16
#define MAX_FILENAME 256
#define INCCM const
#define NUM_TRANSIENTS 12
#define TRANSIENT_SAMPLE_LENGTH  2205

// Transient volume table for envelope/decay control
extern INCCM float transientVolumeTable[69];
// Array of transient sample data (8-bit signed PCM)
extern INCCM uint8_t transientData[NUM_TRANSIENTS][TRANSIENT_SAMPLE_LENGTH];
// Sample names for debugging/reference
extern char* transientNames[NUM_TRANSIENTS];

#ifdef ESP_PLATFORM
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
#endif

template <class SamplePrecision>
class PCMPlayer{
public:  
    PCMPlayer(int num_players) {
        this->num_players = num_players;
        if (num_players > MAX_PLAYERS) {
            num_players = MAX_PLAYERS;
        }
        players = new TransientPlayer[num_players]; 
    }
    ~PCMPlayer() {
        delete[] players;
    }
    // Initialize PCMPlayer with sample rate and frequency
    void initialize(FloatType sampleRate, FloatType frequency) {
        setSampleRate(sampleRate);
        setFrequency(frequency);
        reset();
        for (int i = 0; i < num_players; i++) {
            initTransientPlayer(&players[i]);
        }
    }
    // Set/get sample rate
    void setSampleRate(FloatType newSampleRate) {
        sampleRate = newSampleRate;
        updateIndexIncrement();
    }
    FloatType getSampleRate() const {
        return sampleRate;
    }
    // Set/get frequency
    void setFrequency(FloatType newFrequency) {
        frequency = newFrequency;
        updateIndexIncrement();
    }
    FloatType getFrequency() const {
        return frequency;
    }
    void incrementPhase() {
        incrementTransientPhase(&this->players[0]);
    }
    void setGate(bool gateState) {
        if (gateState) {
            for (int i = 0; i < num_players; i++) {
                triggerTransient(&this->players[i], 0, 1.0f); 
            }
        } else {
            for (int i = 0; i < num_players; i++) {
                this->players[i].active = 0;
                tableIndex = 0;
            }
        }
    }
    void setTransientType(int transientType) {
        this->players[0].transient_index = transientType;
    }
    SamplePrecision getSample() {
        return processTransientSample(&this->players[0]);
    }
    // Fill a buffer with samples without incrementing phase
    void fillBuffer(SamplePrecision* buffer, int32_t size) {
        for (int i = 0; i < size; ++i) {
            buffer[i] = processTransientSample(&this->players[0]);
        }
    }
    // Increment phase
    void reset() {
        tableIndex = 0;
    }
    typedef struct {
        char name[64];
        int8_t data[MAX_SAMPLES];
        int length;
    } TransientSample;
    // Transient player state
    struct TransientPlayer {
        int transient_index;        // Which transient sample to play
        int sample_position;        // Current position in the sample
        int envelope_position;      // Position in volume envelope (0-68)
        float base_volume;          // Base volume multiplier
        int active;                 // Is this transient currently playing?
    } player; 
    int num_players = 0; // Initialize static member num_players
    TransientPlayer* players;
private:
    FloatType sampleRate = 48000.0f;
    FloatType frequency = 440.0f; 
    int tableIndexIncrement = 0;
    int tableIndex = 0;
    // Get sample data pointer for a specific transient
    static inline const uint8_t* getTransientData(int transientIndex) {
        if (transientIndex >= 0 && transientIndex < NUM_TRANSIENTS) {
            return transientData[transientIndex];
        }
        return NULL;
    }
    // Get volume multiplier for envelope position (0-68)
    static inline float getTransientVolume(int position) {
        if (position >= 0 && position < 69) {
            return transientVolumeTable[position];
        }
        return 0.0f;
    }
    // Get number of available transients
    static inline int getNumTransients(void) {
        return NUM_TRANSIENTS;
    }
    // Get sample length
    static inline int getTransientSampleLength(void) {
        return TRANSIENT_SAMPLE_LENGTH;
    }
    // Initialize a transient player
    void initTransientPlayer(TransientPlayer* player) {
        player->transient_index = 0;
        player->sample_position = 0;
        player->envelope_position = 0;
        player->base_volume = 1.0f;
        player->active = 0;
    }
    // Trigger a transient sample
    void triggerTransient(TransientPlayer* player, int transient_index, float volume) {
        if (transient_index >= 0 && transient_index < getNumTransients()) {
            player->transient_index = transient_index;
            player->sample_position = 0;
            player->envelope_position = 0;
            player->base_volume = volume;
            player->active = 1;
        }
    }
    // Process one sample of audio
    SamplePrecision processTransientSample(TransientPlayer* player) {
        // Get the current sample data
        const uint8_t* sample_data = getTransientData(player->transient_index);
        if (!sample_data) {
            player->active = 0;
            return 0.0f;
        }
        if (player->active) {
            // Get current sample value (convert from 8-bit signed to float)
            SamplePrecision sample_value = (SamplePrecision)(sample_data[player->sample_position] - 128.0f) / static_cast<SamplePrecision>(127.0f);
            // Apply volume envelope
            SamplePrecision envelope_volume = getTransientVolume(player->envelope_position);
            SamplePrecision output = sample_value * envelope_volume * static_cast<SamplePrecision>(player->base_volume); 
            return output;
        } else return 0.0f;
    }
    void incrementTransientPhase(TransientPlayer* player) {
        // For fixed-point case (Sample16_t), use LUT index
        tableIndex += tableIndexIncrement;
        // Advance positions
        player->sample_position++;
        // Advance envelope more slowly than sample position for longer decay
        if (player->sample_position % 4 == 0) {  // Envelope advances every 4 samples
            player->envelope_position++;
        }
        // Check if we've reached the end
        if (player->sample_position >= getTransientSampleLength() || 
            player->envelope_position >= 69) {
            player->active = 0;
            player->sample_position = 0;
            reset();
        }
    }
    // Update index increments when frequency changes
    void updateIndexIncrement() {
        tableIndexIncrement = static_cast<int32_t>(getTransientSampleLength() * round(frequency / sampleRate));
    }
};
#ifndef ESP_PLATFORM
    }}}
#endif