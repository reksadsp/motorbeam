/*
 * SPDX-FileCopyrightText: 2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#ifndef COMPONENTS_USBAUDIO_INCLUDE_USBAUDIO_H_
#define COMPONENTS_USBAUDIO_INCLUDE_USBAUDIO_H_

#include <memory>
#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

#include "esp_err.h"
#include "esp_log.h"

#include "usb_stream.h"

#include "afk_types.h"
#include "esp_plugin.h"
#include "afk_processor.h"

#define BUFFER_DIVISOR 100

#define BIT3_SPK_START       (0x01 << 3)
#define BIT4_SPK_RESET       (0x01 << 4)

extern EventGroupHandle_t usb_otg_event_group;

#define UAC_INIT_COMPLETE_BIT  (1 << 0)
#define UAC_INIT_PASS_BIT      (1 << 1)
#define UAC_INIT_FAIL_BIT      (1 << 2)

class UAC {

public:
    UAC();
    static esp_err_t start();
    static esp_err_t init();
    static esp_err_t stop();

    static TaskHandle_t task_uac_handle;
    static void task_uac(void* args);
    static void task_dsp(void* args);

    // States
    enum State {
        IDLE,
        ERROR,
        UNINITIALIZED,
        INITIALIZED,
        STREAMING,
        CONNECTED,
        READY,
        ALLOC,
        HOOK,
    };

    // State management
    static State next_state;
    static State current_state;
    static bool isActive;
    static bool isStreaming;

    // UAC config
    static uint32_t s_spk_ch_num;
    static uint32_t s_spk_bit_resolution;
    static uint32_t s_spk_samples_frequence;
    static uint32_t s_buffer_size;
    static EventGroupHandle_t s_evt_handle;

    // Audio config, buffers & processor
    static process_buffer_t s_buffer;
    static Processor processor;

    // Audio buffers memory
    static std::unique_ptr<ProcessData> s_data0;
    static std::unique_ptr<ProcessData> s_data1;

    static void audio_hook();
    static void buffer_allocation();
    static esp_err_t start_streaming_safe();
    static esp_err_t stop_streaming_safe();
    static esp_err_t set_speaker_volume(uint8_t volume_level);
    static void stream_state_changed_cb(usb_stream_state_t event, void *arg);
    static inline bool new_format(uint32_t new_freq, uint32_t new_ch, uint32_t new_bits) {

        // Accept any non-zero sample rate
        if (new_freq == 0) {
            return false;
        }
        bool changed = (s_spk_samples_frequence != new_freq ||
                    s_spk_ch_num != new_ch ||
                    s_spk_bit_resolution != new_bits);
        if (changed) {
            s_spk_samples_frequence = new_freq;
            s_spk_ch_num = new_ch;
            s_spk_bit_resolution = new_bits;
            s_buffer_size = (s_spk_samples_frequence / BUFFER_DIVISOR) *
                        (s_spk_bit_resolution / 8) *
                        s_spk_ch_num;
        }
        return changed;
    }
    static inline void destroy_process_data(ProcessData& data) {

        // Reinit buffer's inputs and outputs
        for (int i = 0; i < data.numInputs; ++i) {
            for (int c = 0; c < data.inputs[i].numChannels; ++c) {
                delete[] data.inputs[i].channelBuffers32[c];
            }
            delete[] data.inputs[i].channelBuffers32;
        }
        delete[] data.inputs;

        for (int i = 0; i < data.numOutputs; ++i) {
            for (int c = 0; c < data.outputs[i].numChannels; ++c) {
                delete[] data.outputs[i].channelBuffers32[c];
            }
            delete[] data.outputs[i].channelBuffers32;
        }
        delete[] data.outputs;
    }
};

#endif /* COMPONENTS_USBAUDIO_INCLUDE_USBAUDIO_H_ */