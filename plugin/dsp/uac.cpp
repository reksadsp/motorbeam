/*
 * SPDX-FileCopyrightText: 2022-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "include/uac.h"
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"

const char *TAG = "UAC_SPK";

// Default USB config
static uint32_t s_spk_ch_num = 2;
static uint32_t s_spk_bit_resolution = 16;
static uint32_t s_spk_samples_frequence = 48000;
static uint32_t s_buffer_size;

// USB event queue
static EventGroupHandle_t s_evt_handle;

// Audio buffers objects
ProcessSetup* UAC::s_setup = nullptr;
ProcessData* UAC::s_data = nullptr;

void UAC::start() {
    init();
    esp_log_level_set("*", ESP_LOG_VERBOSE);
    // Register the state callback to get connect/disconnect event
    ESP_ERROR_CHECK(usb_streaming_state_register((state_callback_t)&stream_state_changed_cb, NULL));
    // Start UAC task
    TaskHandle_t uac_task_handle = NULL;
    BaseType_t ret = xTaskCreatePinnedToCore(task_uac, "task_uac", 4000, (void *)uac_task_handle,
                                UAC_TASK_PRIORITY, NULL, 0);
    assert(ret == pdTRUE);
}

void UAC::init() {
    esp_log_level_set("*", ESP_LOG_VERBOSE);
    esp_err_t ret = ESP_FAIL;
    s_evt_handle = xEventGroupCreate();
    if (s_evt_handle == NULL) {
        ESP_LOGE(TAG, "line-%u event group create failed", __LINE__);
        assert(0);
    }
    // Match any frequency of audio device we will find
    s_buffer_size = (s_spk_samples_frequence / BUFFER_DIVISOR) *
                   (s_spk_bit_resolution / 8) *
                  s_spk_ch_num;
    uac_config_t uac_config = {};
    uac_config.spk_ch_num = UAC_CH_ANY,
    uac_config.spk_bit_resolution = UAC_BITS_ANY,
    uac_config.spk_samples_frequence = UAC_FREQUENCY_ANY,
    uac_config.spk_buf_size = s_buffer_size,
    //uac_config.flags = FLAG_UAC_SPK_SUSPEND_AFTER_START,
    ret = uac_streaming_config(&uac_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "uac streaming config failed");
    }
}

bool UAC::stream_state_check(size_t size, size_t index) {
    esp_log_level_set("*", ESP_LOG_VERBOSE);
    if (size) {
        ESP_LOGD(TAG, "UAC SPK: get frame list size = %u, current = %u", size, index);
        uac_frame_size_t *spk_frame_list = (uac_frame_size_t *)malloc(size * sizeof(uac_frame_size_t));
        uac_frame_size_list_get(STREAM_UAC_SPK, spk_frame_list, NULL, NULL);
        uac_frame_size_t &frame = spk_frame_list[index];
        for (size_t i = 0; i < size; i++) {
            ESP_LOGD(TAG, "\t [%u] ch_num = %u, bit_resolution = %u, samples_frequence = %" PRIu32 ", samples_frequence_min = %" PRIu32 ", samples_frequence_max = %" PRIu32,
                i, spk_frame_list[i].ch_num, spk_frame_list[i].bit_resolution, spk_frame_list[i].samples_frequence,
                spk_frame_list[i].samples_frequence_min, spk_frame_list[i].samples_frequence_max);
        }
        // Update UAC 
        if (update_stream(frame.samples_frequence, frame.ch_num, frame.bit_resolution)) {
            // Reinitialize UAC
            UAC::init();
            if (s_spk_samples_frequence) {
                xEventGroupSetBits(s_evt_handle, BIT4_SPK_RESET);
            }
            xEventGroupSetBits(s_evt_handle, BIT3_SPK_START);
            ESP_LOGD(TAG, "UAC SPK: use frame[%u] ch_num = %" PRIu32 ", bit_resolution = %" PRIu32 ", samples_frequence = %" PRIu32,
                index, s_spk_ch_num, s_spk_bit_resolution, s_spk_samples_frequence);
            free(spk_frame_list);
        }
        return true;
    } else {
        ESP_LOGW(TAG, "UAC SPK: get frame list size = %u", size);
        return false;
    }
}

bool UAC::update_process(ProcessSetup* setup, ProcessData* data) {
    esp_log_level_set("*", ESP_LOG_VERBOSE);
    // Clean up previous data
    destroy_process(data);
    // Configure setup 
    setup = new ProcessSetup();
    setup->sampleRate = (FloatType) s_spk_samples_frequence;
    uint32_t numSamples = s_spk_samples_frequence / BUFFER_DIVISOR;
    setup->maxSamplesPerBlock = numSamples;
    ////processor.setupProcessing(*setup);
    // Configure data
    data = new ProcessData();
    data->numSamples = numSamples;
    data->numOutputs = s_spk_ch_num;
    data->numInputs = 0;
    // Allocate output buses
    if (data->numOutputs > 0) {
        data->outputs = new AudioBusBuffers[data->numOutputs];
        if (data->outputs == nullptr) {
            ESP_LOGE(TAG, "Failed to allocate memory for output buses");
            destroy_process(data);  // Clean up memory before breaking
            return false;
        }
        for (int i = 0; i < data->numOutputs; ++i) {
            data->outputs[i].numChannels = data->numOutputs;
            data->outputs[i].channelBuffers32 = new Sample32_t*[data->numOutputs];
            if (data->outputs[i].channelBuffers32 == nullptr) {
                ESP_LOGE(TAG, "Failed to allocate memory for output channels");
                destroy_process(data);  // Clean up memory before breaking
                return false;
            }
            for (int c = 0; c < data->numOutputs; ++c) {
                data->outputs[i].channelBuffers32[c] = new Sample32_t[data->numSamples]();
                if (data->outputs[i].channelBuffers32[c] == nullptr) {
                    ESP_LOGE(TAG, "Failed to allocate memory for output buffer");
                    destroy_process(data);  // Clean up memory before breaking
                    return false;
                }
            }
        }
    }
    if (data == nullptr) {
        ESP_LOGE(TAG, "Failed to allocate memory for s_data");
        return false;
    }
    return true;
}

void UAC::task_uac(void* args) {
    esp_log_level_set("*", ESP_LOG_VERBOSE);
    // Start usb streaming, UAC will not start streaming because SUSPEND_AFTER_START flag is set
    ESP_ERROR_CHECK(usb_streaming_start());
    ESP_ERROR_CHECK(usb_streaming_connect_wait(portMAX_DELAY));
    // Wait for speaker device ready
    xEventGroupWaitBits(s_evt_handle, BIT3_SPK_START, false, false, portMAX_DELAY);
    while (1) {
        xEventGroupWaitBits(s_evt_handle, BIT3_SPK_START, true, false, portMAX_DELAY);
        // Manually resume the speaker because SUSPEND_AFTER_START flags is set
        // ESP_ERROR_CHECK(usb_streaming_control(STREAM_UAC_SPK, CTRL_RESUME, NULL));
        usb_streaming_control(STREAM_UAC_SPK, CTRL_UAC_VOLUME, (void *)80);
        //processor.setActive(true);
        ESP_LOGD(TAG, "speaker resume");
        while (1) {
            // Ensure s_data is valid before proceeding
            if (s_data == nullptr || s_data->numOutputs < 1) {
                ESP_LOGE(TAG, "Non-valid data");
                vTaskDelay(pdMS_TO_TICKS(1000));
                continue;  // Skip and mute the speaker if no data is available
            }
            // Process the data before writing
            //processor.process(*s_data);
            // Write the data to the USB speaker
            for (int i = 0; i < s_data->numOutputs; ++i) {
                uac_spk_streaming_write(s_data->outputs[i].channelBuffers32[0], s_data->numSamples * sizeof(Sample32_t), pdMS_TO_TICKS(1000));
            }
            // Wait 10 ms to maintain 48kHz real-time rate
            // vTaskDelay(pdMS_TO_TICKS(10));
            // Handle any reset or start events after the delay
            if (xEventGroupGetBits(s_evt_handle) & (BIT4_SPK_RESET | BIT3_SPK_START)) {
                // disconnect happens, we may need to reset the frequency of the speaker
                xEventGroupClearBits(s_evt_handle, BIT4_SPK_RESET);
            }
        }
        break;
    }
    while (1) {
        vTaskDelay(100);
    }
}

void UAC::stream_state_changed_cb(usb_stream_state_t event, void *arg) {
    esp_log_level_set("*", ESP_LOG_VERBOSE);
    switch (event) {
        case STREAM_CONNECTED: {
            // Get UAC stream context
            size_t frame_size = 0;
            size_t frame_index = 0;
            uac_frame_size_list_get(STREAM_UAC_SPK, NULL, &frame_size, &frame_index);
            // Verify Frame context
            if (stream_state_check(frame_size, frame_index)) {
                ESP_LOGD(TAG, "Device connected");
                // Update //processor
                if (update_process(s_setup, s_data)) {
                    //processor.initialize(nullptr);
                    ESP_LOGD(TAG, "Audio //processor initialized");
                    break;
                }
            } else {
                ESP_LOGE(TAG, "Device error");
                break;
            }
            break;
        }
        case STREAM_DISCONNECTED: {
            // Clean up previous data
            ESP_LOGD(TAG, "Device disconnected");
            destroy_process(s_data);
            s_data = nullptr;
            break;
        }
        default: {
            ESP_LOGE(TAG, "Unknown event");
            break;
        }
    }
}

void UAC::destroy_process(ProcessData* data) {
    //processor.terminate();
    if (data == nullptr) return;

    for (int i = 0; i < data->numInputs; ++i) {
        for (int c = 0; c < data->inputs[i].numChannels; ++c) {
            delete[] data->inputs[i].channelBuffers32[c];
        }
        delete[] data->inputs[i].channelBuffers32;
    }
    delete[] data->inputs;

    for (int i = 0; i < data->numOutputs; ++i) {
        for (int c = 0; c < data->outputs[i].numChannels; ++c) {
            delete[] data->outputs[i].channelBuffers32[c];
        }
        delete[] data->outputs[i].channelBuffers32;
    }
    delete[] data->outputs;

    delete data;
}

bool UAC::update_stream(FloatType new_freq, uint32_t new_ch, uint32_t new_bits) {
    bool changed = (s_spk_samples_frequence != new_freq ||
                    s_spk_ch_num != new_ch ||
                    s_spk_bit_resolution != new_bits);

    if (changed) {
        s_spk_samples_frequence = new_freq;
        s_spk_ch_num = new_ch;
        s_spk_bit_resolution = new_bits;
    }

    return changed;
}