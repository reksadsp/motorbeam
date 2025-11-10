#pragma once

#include "afk_types.h"
#include <vector>
#include <cmath>
#include <algorithm>

#ifndef ESP_PLATFORM
    namespace Steinberg {
    namespace Vst {
    namespace Afk {
#endif

// Forward declaration for ChannelNode
template <class SamplePrecision>
class MixerChannel;
template <class SamplePrecision>
class MixerChannelNode;

// Custom chained list node for channel instances
template <class SamplePrecision>
class MixerChannelNode {
public:
    MixerChannelNode* next;
    MixerChannel<SamplePrecision> channel;
    MixerChannelNode() : next(nullptr) {}
};

template <class SamplePrecision>
class Mixer {
public:
    Mixer() : channelSelect(0), channelNumber(0), activeCount(0) {
        // Create initial pool of channel nodes
        MixerChannelNode<SamplePrecision>* current = nullptr;
        for (size_t i = 0; i < MAX_CHANNELS; ++i) {
            MixerChannelNode<SamplePrecision>* node = new MixerChannelNode<SamplePrecision>();
            if (!head) {
                head = node;
            } else {
                current->next = node;
            }
            current = node;
        }
        tail = current;
    }
    ~Mixer() {
        MixerChannelNode<SamplePrecision>* current = head;
        while (current) {
            MixerChannelNode<SamplePrecision>* next = current->next;
            delete current;
            current = next;
        }
    } 
    std::unique_ptr<MixerChannel<SamplePrecision>> allocateChannel() {
        MixerChannelNode<SamplePrecision>* current = head;
        while (current) {
            if (!current->channel.isActive) {
                current->channel.setPan(0);
                current->channel.setVolume(0);
                channelNumber++;
                return std::unique_ptr<MixerChannel<SamplePrecision>>(&current->channel);
            }
            current = current->next;
        }
        return nullptr; // All channels are in use
    }
    void deallocateChannel(std::unique_ptr<MixerChannel<SamplePrecision>>& channel) {
        if (!channel) return;
        MixerChannelNode<SamplePrecision>* current = head;
        MixerChannelNode<SamplePrecision>* prev = nullptr;
        // Find the node containing this channel
        while (current && &current->channel != channel.get()) {
            prev = current;
            current = current->next;
        }
        if (current) {
            current->channel.isActive = false;
            channelNumber--;
            channel.release(); // Release ownership
        }
    }
    void processAudioSample(SamplePrecision* inputs, SamplePrecision* outputs) {
        // Mono input: feed inputs[0] to each active channel
        MixerChannelNode<SamplePrecision>* current = head;
        while (current) {
            if (current->channel.isActive) {
                current->channel.process(inputs[0], outputs);
            }
            current = current->next;
        }
    }
    void setChannelSelect(int value) { channelSelect = std::clamp(value, 0, channelNumber - 1); }
    int getChannelSelect() const { return channelSelect; }
    void setChannelLevel(FloatType value) {
        MixerChannelNode<SamplePrecision>* current = head;
        for (int i = 0; i < channelSelect && current; i++) {
            current = current->next;
        }
        if (current) {
            current->channel.setVolume(value);
        }
    }
    FloatType getChannelLevel() const {
        MixerChannelNode<SamplePrecision>* current = head;
        for (int i = 0; i < channelSelect && current; i++) {
            current = current->next;
        }
        return current ? current->channel.getVolume() : 0.0;
    }
    void setChannelPan(FloatType value) {
        MixerChannelNode<SamplePrecision>* current = head;
        for (int i = 0; i < channelSelect && current; i++) {
            current = current->next;
        }
        if (current) {
            current->channel.setPan(value);
        }
    }
    int getChannelPan() const {
        MixerChannelNode<SamplePrecision>* current = head;
        for (int i = 0; i < channelSelect && current; i++) {
            current = current->next;
        }
        return current ? current->channel.getPan() : 0;
    } 
    void setMute(bool mute) {
        MixerChannelNode<SamplePrecision>* current = head;
        for (int i = 0; i < channelSelect && current; i++) {
            current = current->next;
        }
        if (current) {
            current->channel.isActive = mute;
            activeCount += mute ? -1 : 1;
        }
    }
    int getActiveCount() const { return activeCount; }
    void setActiveChannelNumber(int value) { 
        MixerChannelNode<SamplePrecision>* current = head;
        value = std::clamp(value, 0, MAX_CHANNELS);
        
        // Enable channels until we reach the desired count
        for (int i = 0; i < channelNumber && current; i++) {
            if (activeCount < value && !current->channel.isActive && i < value) {
                current->channel.isActive = true;
                activeCount++;
            } else if (activeCount > value && current->channel.isActive) {
                current->channel.isActive = false;
                activeCount--;
            }
            current = current->next;
        }
    }
    private:
    MixerChannelNode<SamplePrecision>* head = nullptr;
    MixerChannelNode<SamplePrecision>* tail = nullptr;
    static constexpr int MAX_CHANNELS = 16;
    int channelSelect;
    int channelNumber;
    int activeCount;
};
/**
 * @brief Template class for handling audio mixing with pan and volume controls
 * 
 * This class provides a flexible way to mix audio channels with independent
 * pan and volume controls. It supports both floating-point and fixed-point
 * precision through template specialization.
 */
template <class SamplePrecision>
class MixerChannel {
public:
    bool isActive = false;
    MixerChannel() : isActive(false), pan(0), volume(0) {}
    /**
     * @brief Set the pan position
     * 
     * @param value Pan value (-100 to 100)
     */
    void setPan(int value) { pan = std::clamp(value, -100, 100); updatePanCoefficients(); }
    /**
     * @brief Set the volume in dB
     * 
     * @param db Volume in dB (-inf to 6)
     */
    void setVolume(FloatType db) {
        volume = std::clamp(db, static_cast<FloatType>(-120.0f), static_cast<FloatType>(6.0f));
        // Compute linear gain from dB using float math
        gain = static_cast<SamplePrecision>(std::pow(10.0f, static_cast<float>(volume) / 20.0f));
    }
    /**
     * @brief Get the current volume in dB
     * 
     * @return Current volume in dB
     */
    FloatType getVolume() const { return volume; }
    /**
     * @brief Get the current gain value
     * 
     * @return Current linear gain value
     */
    FloatType getGain() const { return gain; }
    /**
     * @brief Get the current left pan coefficient
     * 
     * @return Current left pan coefficient
     */
    FloatType getLeftCoeff() const { return leftCoeff; }
    /**
     * @brief Get the current right pan coefficient
     * 
     * @return Current right pan coefficient
     */
    FloatType getRightCoeff() const { return rightCoeff; }
    /**
     * @brief Process a single sample and apply pan and volume
     * 
     * @param input Input sample
     * @param outputs Array of output samples, one per channel
     */
    void process(SamplePrecision input, SamplePrecision* outputs) {
        if (!isActive) {
            outputs[0] += static_cast<SamplePrecision>(0.0);
            outputs[1] += static_cast<SamplePrecision>(0.0);
            return;
        };
        // Apply gain and pan
        SamplePrecision scaled = static_cast<SamplePrecision>(input * gain);
        outputs[0] += static_cast<SamplePrecision>(scaled * leftCoeff);
        outputs[1] += static_cast<SamplePrecision>(scaled * rightCoeff);
    }
    void updatePanCoefficients() {
        FloatType panCoeff = static_cast<FloatType>((pan + 100.0f) / 200.0f);
        leftCoeff = static_cast<SamplePrecision>(std::sqrt(static_cast<FloatType>(1.0f) - panCoeff));
        rightCoeff = static_cast<SamplePrecision>(std::sqrt(panCoeff));
    }
private:
    int pan;
    FloatType volume;
    SamplePrecision gain;
    SamplePrecision leftCoeff;
    SamplePrecision rightCoeff;
};

#ifndef ESP_PLATFORM
} // namespace Afk
} // namespace Vst
} // namespace Steinberg
#endif
