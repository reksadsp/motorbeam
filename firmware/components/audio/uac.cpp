/*
 * SPDX-FileCopyrightText: 2022-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <uac.h>
#include <gpio.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "usb_stream.h"
#include "freertos/semphr.h"

UAC::UAC() {}

// Initialize static members
TaskHandle_t UAC::task_uac_handle = NULL;
EventGroupHandle_t usb_otg_event_group;
EventGroupHandle_t UAC::s_evt_handle = nullptr;
enum UacEventBits {
    UAC_EVENT_CONNECTED = (1 << 0),
    UAC_EVENT_SPEAKER_READY = (1 << 1),
    UAC_EVENT_ALL = (UAC_EVENT_CONNECTED | UAC_EVENT_SPEAKER_READY)
};

// Sync primitives
static SemaphoreHandle_t s_buf_mutex;
static SemaphoreHandle_t s_sem_data_ready;
static SemaphoreHandle_t s_sem_space_available;    

Processor UAC::processor = Processor();

process_buffer_t UAC::s_buffer;
std::unique_ptr<ProcessData> UAC::s_data0 = nullptr;
std::unique_ptr<ProcessData> UAC::s_data1 = nullptr;
// Transmit buffer for interleaved audio (int16_t)
static int16_t* s_tx_interleaved = nullptr;

// Initialize state values
UAC::State UAC::next_state = IDLE;
UAC::State UAC::current_state = IDLE;
bool UAC::isActive = false;
bool UAC::isStreaming = false;

// Default config
uint32_t UAC::s_spk_ch_num = 2;
uint32_t UAC::s_spk_bit_resolution = 16;
uint32_t UAC::s_spk_samples_frequence = 48000;
uint32_t UAC::s_buffer_size;

esp_err_t UAC::init() {

    #ifdef CONFIG_USB_HOST
        // USB mode select host
        const gpio_config_t io_config = {
            .pin_bit_mask = BIT64(GPIO_NUM_18),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE
        };
        ESP_ERROR_CHECK(gpio_config(&io_config));
        ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_18, 1));

        // Set host usb dev power mode
        const gpio_config_t power_io_config = {
            .pin_bit_mask = BIT64(GPIO_NUM_17) | BIT64(GPIO_NUM_12) | BIT64(GPIO_NUM_13),
            .mode = GPIO_MODE_OUTPUT,
            .pull_up_en = GPIO_PULLUP_DISABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE
        };
        ESP_ERROR_CHECK(gpio_config(&power_io_config));

        ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_17, 1)); // Configure the limiter 500mA
        ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_12, 0));
        ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_13, 0)); // Turn power off
        vTaskDelay(pdMS_TO_TICKS(10));
        ESP_ERROR_CHECK(gpio_set_level(GPIO_NUM_12, 1)); // Turn on usb dev power mode
    #endif

    esp_err_t init_ret = ESP_FAIL;

    UAC::processor.embedded = true;
    UAC::processor.initialize(nullptr);
    printf("Audio processor initialized successfully\n");

    // Init UAC with retry logic
    const int max_init_retries = 3;
    for (int i = 0; i < max_init_retries && init_ret != ESP_OK; i++) {

        UAC::s_buffer_size = (UAC::s_spk_samples_frequence / BUFFER_DIVISOR) * (UAC::s_spk_bit_resolution / 8) * UAC::s_spk_ch_num;

        if(i > 0) {
            // Ensure USB streaming is stopped before reconfiguring
            init_ret = usb_streaming_stop();
            if (init_ret != ESP_OK && init_ret != ESP_ERR_INVALID_STATE) {
                printf("Warning: Failed to stop USB streaming: %s\n", esp_err_to_name(init_ret));
                continue;
            } else {
                printf("USB streaming stopped successfully\n");
            }
        }

        // Create the config to accept any frequency of audio device we can found 
        uac_config_t uac_config = {};
        uac_config.spk_ch_num = UAC_CH_ANY;
        uac_config.spk_bit_resolution = UAC_BITS_ANY;
        uac_config.spk_samples_frequence = UAC::s_spk_samples_frequence;
        // Use a few blocks of buffering to avoid ringbuf saturation
        uac_config.spk_buf_size = UAC::s_buffer_size * 4;
        printf("Configuring UAC with %dHz, %d-bit, %d channels\n", 
                    (int)uac_config.spk_samples_frequence, 
                    (int)uac_config.spk_bit_resolution,
                    (int)uac_config.spk_ch_num);
        // Don't use SUSPEND_AFTER_START to avoid suspend/resume issues
        uac_config.flags = 0,

        // Init UAC config
        init_ret = uac_streaming_config(&uac_config);
        if (init_ret != ESP_OK) {
            printf("UAC streaming config failed\n");
            continue;
        } else {
            printf("UAC streaming configurated successfully\n");
            vTaskDelay(pdMS_TO_TICKS(100));  // Give time for USB stack to stabilize
        }

        // Create the event group
        if (UAC::s_evt_handle == nullptr) {
            UAC::s_evt_handle = xEventGroupCreate();
            if (UAC::s_evt_handle == nullptr) {
                printf("Failed to create event group\n");
                continue;
            } else {
                printf("Event group created successfully\n");
            }
        }
        // Now it's safe to clear the bits
        xEventGroupClearBits(UAC::s_evt_handle, BIT3_SPK_START | BIT4_SPK_RESET);
        
        // Register the state callback before starting USB
        init_ret = usb_streaming_state_register(&UAC::stream_state_changed_cb, NULL);
        if (init_ret != ESP_OK) {
            printf("Failed to register state callback: %s\n", esp_err_to_name(init_ret));
            continue;
        } else {
            printf("State callback registered successfully\n");
            // Give some time for USB stack to initialize
            vTaskDelay(pdMS_TO_TICKS(100));
            return init_ret;
        }
    }
    return init_ret;
}

void UAC::audio_hook() {
    uint32_t write_period_ms = (UAC::s_buffer.setup->maxSamplesPerBlock * 1000) / UAC::s_spk_samples_frequence;
    const TickType_t period_ticks = pdMS_TO_TICKS(write_period_ms);
    TickType_t last_wake = xTaskGetTickCount();
    printf("Entering Audio Hook\n");
    xEventGroupSetBits(usb_otg_event_group, UAC_INIT_PASS_BIT);
    while(true) {
            // Exit on reset
        if (xEventGroupGetBits(UAC::s_evt_handle) & BIT4_SPK_RESET) {
            break;
        }

        // Wait for a produced block
        if (xSemaphoreTake(s_sem_data_ready, period_ticks * 2) != pdTRUE) {
            // Timeout: try again (prevents deadlock if producer stalls)
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }

        // Lock during read of the pointer only; interleave from read_data safely
        if (xSemaphoreTake(s_buf_mutex, portMAX_DELAY) != pdTRUE) {
            // Return the data token so we don't leak
            xSemaphoreGive(s_sem_data_ready);
            continue;
        }
        ProcessData* read = UAC::s_buffer.read_data;  // snapshot pointer
        xSemaphoreGive(s_buf_mutex);
        // Interleave planar buffers into a single TX buffer
        const uint32_t numSamples = read->numSamples;
        const uint32_t numCh = UAC::s_spk_ch_num;
        if (!s_tx_interleaved) {
            // Allocate on first use as a safeguard
            size_t interleaved_count = static_cast<size_t>(numSamples) * numCh;
            s_tx_interleaved = new (std::nothrow) int16_t[interleaved_count]();
        }
        if (!UAC::s_buffer.read_data->outputs || !UAC::s_buffer.read_data->outputs[0].channelBuffers16 || !s_tx_interleaved) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }
        if (numCh == 1) {
            memcpy(s_tx_interleaved, UAC::s_buffer.read_data->outputs[0].channelBuffers16[0], numSamples * sizeof(int16_t));
        } else {
            for (uint32_t n = 0; n < numSamples; ++n) {
                for (uint32_t c = 0; c < numCh; ++c) {
                    s_tx_interleaved[n * numCh + c] = UAC::s_buffer.read_data->outputs[0].channelBuffers16[c][n];
                }
            }
        }
        const size_t bytes_to_send = static_cast<size_t>(numSamples) * numCh * sizeof(int16_t);
        esp_err_t write_ret = uac_spk_streaming_write(s_tx_interleaved, bytes_to_send, period_ticks * 2);
        if (write_ret == ESP_ERR_TIMEOUT) {
            // Keep data token until next try? Safer: release space to let producer run.
            vTaskDelay(period_ticks);
            xSemaphoreGive(s_sem_space_available);
            continue;
        }

        // Writer consumed the frame; allow producer to write a new one
        xSemaphoreGive(s_sem_space_available);

        // Pace one block per period
        vTaskDelayUntil(&last_wake, period_ticks);
    }
}

void UAC::buffer_allocation() {

    // Clean up previous data if it exists
    if (UAC::s_data0) {
        UAC::destroy_process_data(*UAC::s_data0);
    }
    if (UAC::s_data1) {
        UAC::destroy_process_data(*UAC::s_data1);
    }

    //Create pointers
    UAC::s_buffer.setup = std::make_unique<ProcessSetup>();
    UAC::s_data0 = std::make_unique<ProcessData>();
    UAC::s_data1 = std::make_unique<ProcessData>();   

    // Configure setup 
    UAC::s_buffer.setup->sampleRate = (FloatType) UAC::s_spk_samples_frequence;
    uint32_t numSamples = UAC::s_spk_samples_frequence / BUFFER_DIVISOR;
    UAC::s_buffer.setup->maxSamplesPerBlock = numSamples;
    UAC::processor.setupProcessing(*UAC::s_buffer.setup);

    // Configure write data
    UAC::s_data0->numSamples = numSamples;
    UAC::s_data0->numOutputs = UAC::s_spk_ch_num;
    UAC::s_data0->numInputs = 0;

    // Configure read data
    UAC::s_data1->numSamples = numSamples;
    UAC::s_data1->numOutputs = UAC::s_spk_ch_num;
    UAC::s_data1->numInputs = 0;

    // Allocate write output buses
    printf("Allocating write output buses\n");
    if (UAC::s_data0->numOutputs > 0) {
        UAC::s_data0->outputs = new AudioBusBuffers[UAC::s_data0->numOutputs];

        // Allocate write output channels
        printf("Allocating write output channels\n");
        for (int i = 0; i < UAC::s_data0->numOutputs; ++i) {
            UAC::s_data0->outputs[i].numChannels = UAC::s_data0->numOutputs;
            UAC::s_data0->outputs[i].channelBuffers16 = new int16_t*[UAC::s_data0->numOutputs];//SampleType*[UAC::s_data0->numOutputs];


            // Allocate write output buffers
            printf("Allocating write output buffers of channel %d\n", i+1);
            for (int c = 0; c < UAC::s_data0->numOutputs; ++c) {
                // Proper memory allocation for SampleType
                UAC::s_data0->outputs[i].channelBuffers16[c] = new (std::nothrow) int16_t[UAC::s_data0->numSamples]();//SampleType[UAC::s_data0->numSamples](); 
            }
        }
    }

    UAC::s_buffer.write_data = UAC::s_data0.get();

    // Allocate read output buses
    printf("Allocating read output buses\n");
    if (UAC::s_data1->numOutputs > 0) {
        UAC::s_data1->outputs = new AudioBusBuffers[UAC::s_data1->numOutputs];

        // Allocate read output channels
        printf("Allocating read output channels\n");
        for (int i = 0; i < UAC::s_data1->numOutputs; ++i) {
            UAC::s_data1->outputs[i].numChannels = UAC::s_data1->numOutputs;
            UAC::s_data1->outputs[i].channelBuffers16 = new int16_t*[UAC::s_data1->numOutputs];

            // Allocate read output buffers
            printf("Allocating read output buffers of channel %d\n", i+1);
            for (int c = 0; c < UAC::s_data1->numOutputs; ++c) {
                // Proper memory allocation for SampleType
                UAC::s_data1->outputs[i].channelBuffers16[c] = new (std::nothrow) int16_t[UAC::s_data1->numSamples](); 
            }
        }
    }

    UAC::s_buffer.read_data = UAC::s_data1.get();

    // Allocate or resize interleaved TX buffer (int16)
    size_t interleaved_count = static_cast<size_t>(numSamples) * UAC::s_spk_ch_num; // samples * channels
    // Free any previous buffer
    if (s_tx_interleaved) {
        delete[] s_tx_interleaved;
        s_tx_interleaved = nullptr;
    }
    s_tx_interleaved = new (std::nothrow) int16_t[interleaved_count]();
}

esp_err_t UAC::start_streaming_safe() {
    // Ensure we're not already streaming
    if (UAC::isStreaming) {
        printf("USB streaming already active\n");
        return ESP_OK;
    }
    
    // Add a small delay to ensure any previous operations are complete
    vTaskDelay(pdMS_TO_TICKS(200));
    
    // Start USB streaming
    esp_err_t ret = usb_streaming_start();
    
    // Check the result
    if (ret == ESP_OK || ret == ESP_ERR_INVALID_STATE) {
        // Both ESP_OK and ESP_ERR_INVALID_STATE can indicate success
        // depending on the driver implementation
        UAC::isStreaming = true;
        // Add a small delay to allow the USB stack to stabilize
        vTaskDelay(pdMS_TO_TICKS(200));
        return ESP_OK;
    }
    
    if (UAC::isStreaming) {
        stop_streaming_safe();
    }
    
    return ret;
}

esp_err_t UAC::stop_streaming_safe() {
    esp_err_t ret = ESP_OK;
    
    // Only try to stop if we think we're streaming
    if (UAC::isStreaming) {
        ret = usb_streaming_stop();
        if (ret == ESP_OK) {
            UAC::isStreaming = false;
            // Add extra delay to ensure all resources are properly released
            vTaskDelay(pdMS_TO_TICKS(200));
            return ESP_OK;
        }
        return ret;
    }
    
    // If we get here, we weren't streaming, but we should still ensure the port is deinitialized
    printf("Streaming not active, ensuring clean state\n");
    vTaskDelay(pdMS_TO_TICKS(100));
    return ESP_OK;
}

// Function to set speaker volume
esp_err_t UAC::set_speaker_volume(uint8_t volume_level) {
    // Volume level should be between 0-100 (percentage)
    if (volume_level > 100) {
        volume_level = 100;
    }
    
    // Convert percentage to the actual volume range expected by the device
    // Most USB audio devices expect volume in a specific range (e.g., 0-255 or 0-65535)
    // You might need to adjust this based on your device's specifications
    void* actual_volume = (void*) ((volume_level * 255) / 100);  // Scale to 0-255
    
    usb_streaming_control(STREAM_UAC_SPK, CTRL_UAC_VOLUME, actual_volume);
    return ESP_OK;
}

void UAC::task_dsp(void* args) {
    while (true) {
        // Exit quickly on reset
        if (xEventGroupGetBits(UAC::s_evt_handle) & BIT4_SPK_RESET) {
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        // Wait for space to produce into write buffer
        if (xSemaphoreTake(s_sem_space_available, portMAX_DELAY) != pdTRUE) continue;

        // Produce into s_buffer.write_data
        esp_err_t ret = UAC::processor.process(*UAC::s_buffer.write_data);
        if (ret != ESP_OK) {
            // On error, return space and back off
            xSemaphoreGive(s_sem_space_available);
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }

        // Swap write/read under mutex
        if (xSemaphoreTake(s_buf_mutex, portMAX_DELAY) == pdTRUE) {
            std::swap(UAC::s_buffer.write_data, UAC::s_buffer.read_data);
            xSemaphoreGive(s_buf_mutex);
        } else {
            // Could not lock: return space to avoid deadlock
            xSemaphoreGive(s_sem_space_available);
            continue;
        }

        // Signal data ready for consumer
        xSemaphoreGive(s_sem_data_ready);
    }
}

void UAC::task_uac(void* args) { 
    printf("===================================================\n");
    printf("Starting UAC task\n");
    printf("===================================================\n");

    UAC::next_state = UAC::UNINITIALIZED;

    static esp_err_t ret;
    static EventBits_t bits = 0;
    static int connect_retries = 0;
    static int speaker_retries = 0;
    const int max_connect_retries = 3;
    const int max_speaker_retries = 3;

    while (true) {

        UAC::current_state = UAC::next_state;

        //UAC connection state machine operation logic

        switch (UAC::current_state) {

        case UAC::IDLE:
            ret = ESP_FAIL;
            break;

        case UAC::UNINITIALIZED:
            // Initialize UAC
            printf("Initializing UAC attempt\n");
            ret = UAC::init();
            break;
            
        case UAC::INITIALIZED:
            // Start USB streaming
            printf("Starting USB streaming attempt %d/%d...\n", speaker_retries + 1, max_speaker_retries);
            ret = UAC::start_streaming_safe();
            break;

        case UAC::STREAMING:
            // Connect to USB device
            printf("Waiting for USB connection attempt %d/%d...\n", connect_retries + 1, max_connect_retries);
            ret = usb_streaming_connect_wait(pdMS_TO_TICKS(1000));
            break;
 
        case UAC::CONNECTED:
            // Add a small delay to allow speaker to be ready 
            vTaskDelay(pdMS_TO_TICKS(10));
            printf("Waiting for speaker to be ready, attempt %d/%d...\n", speaker_retries + 1, max_speaker_retries);
            bits = xEventGroupWaitBits(
                    UAC::s_evt_handle, 
                    BIT3_SPK_START, 
                    pdTRUE,  // Clear on exit
                    pdFALSE, // Wait for any bit
                    pdMS_TO_TICKS(100));
            break;

        case UAC::READY:
            // Reset sync state
            if (s_sem_data_ready) { while (xSemaphoreTake(s_sem_data_ready, 0) == pdTRUE) {} }
            if (s_sem_space_available) { while (xSemaphoreTake(s_sem_space_available, 0) == pdTRUE) {} xSemaphoreGive(s_sem_space_available); }
            // Allocate memory for UAC
            printf("Calling UAC::buffer_allocation()...\n");
            UAC::buffer_allocation();
            break;

        case UAC::ALLOC:
            // Activate UAC processor
            printf("Calling UAC::processor.setActive(true)...\n");
            UAC::processor.setActive(true);
            break;

        case UAC::HOOK:
            // If a reset was requested (format change or disconnect), skip starting the audio hook
            if (xEventGroupGetBits(UAC::s_evt_handle) & BIT4_SPK_RESET) {
                printf("HOOK: reset pending, transitioning to READY for re-allocation\n");
                UAC::next_state = UAC::READY;
                break;
            }
            // Send and acknowledge start signal
            xEventGroupSetBits(UAC::s_evt_handle, BIT3_SPK_START);
            printf("Waiting for BIT3_SPK_START confirmation in HOOK state...\n");
            bits = xEventGroupWaitBits(UAC::s_evt_handle, BIT3_SPK_START, false, false, pdMS_TO_TICKS(5000));  
            if ((bits & BIT3_SPK_START) == 0) {
                // Timeout: go to ERROR
                break;
            }
            printf("Starting audio hook...\n");
            // Start audio hook 
            UAC::audio_hook();
            // If a reset was requested during audio, transition to READY to reallocate
            if (xEventGroupGetBits(UAC::s_evt_handle) & BIT4_SPK_RESET) {
                printf("Audio hook returned due to reset, preparing re-allocation\n");
                xEventGroupClearBits(UAC::s_evt_handle, BIT4_SPK_RESET);
                UAC::next_state = UAC::READY;
                break;
            }
            UAC::isActive = true;
            UAC::set_speaker_volume(40);
            UAC::next_state = UAC::IDLE;   
            break;
            
        case UAC::ERROR:
            xEventGroupSetBits(usb_otg_event_group, UAC_INIT_FAIL_BIT);

            printf("===================================================\n");
            printf("UAC ERROR\n");
            printf("===================================================\n");
            UAC::stop();
            break;
        }

        // UAC connection state machine future state logic

        switch (UAC::current_state) {

        case UAC::IDLE:
            if (UAC::isActive) {
                UAC::next_state = UAC::IDLE;
            } else {
                UAC::next_state = UAC::UNINITIALIZED;
            }
            break;

        case UAC::UNINITIALIZED:
            if (ret == ESP_OK) {
                printf("===================================================\n");
                printf("UAC initialized successfully\n");
                printf("===================================================\n");
                UAC::next_state = UAC::INITIALIZED;
            } else {
                printf("UAC uninitialized\n");
                UAC::next_state = UAC::UNINITIALIZED;
            }
            break;

        case UAC::INITIALIZED:
            if (ret == ESP_OK) {
                printf("===================================================\n");
                printf("USB streaming started successfully\n");
                printf("===================================================\n");
                UAC::next_state = UAC::STREAMING;
                speaker_retries = 0;
            } else if (speaker_retries >= max_speaker_retries - 1) {
                printf("Failed to start USB streaming after %d attempts: %s\n", max_speaker_retries, esp_err_to_name(ret));
                UAC::stop_streaming_safe();
                UAC::next_state = UAC::ERROR;
                speaker_retries = 0;
            } else {
                printf("USB streaming attempt %d/%d failed: %s\n", speaker_retries + 1, max_speaker_retries, esp_err_to_name(ret));
                UAC::stop_streaming_safe(); 
                UAC::next_state = UAC::INITIALIZED;
                speaker_retries++;
            }
            break;

        case UAC::STREAMING:
            if (ret == ESP_OK) {
                printf("\n===================================================\n");
                printf("USB device connected\n");
                printf("===================================================\n");
                UAC::next_state = UAC::CONNECTED;
                connect_retries = 0;
                speaker_retries = 0;
            } else if (connect_retries >= max_connect_retries - 1) {
                printf("Failed to connect after %d attempts\n", max_connect_retries);
                UAC::stop_streaming_safe();
                UAC::next_state = UAC::ERROR;
                connect_retries = 0;
            } else if (connect_retries > 0) {
                printf("USB connection attempt %d/%d failed: %s\n", connect_retries + 1, max_connect_retries, esp_err_to_name(ret));
                UAC::stop_streaming_safe(); 
                UAC::next_state = UAC::INITIALIZED;
                connect_retries++;
            } else {
                printf("USB connection attempt 1 failed: %s\n", esp_err_to_name(ret));
                UAC::next_state = UAC::STREAMING;
                connect_retries++;
            }
            break;

        case UAC::CONNECTED:
            if ((bits & BIT3_SPK_START) != 0) {
                printf("===================================================\n");
                printf("Speaker is ready\n");
                printf("===================================================\n");
                UAC::next_state = UAC::READY;
                speaker_retries = 0;
            } else if (speaker_retries >= max_speaker_retries) {
                printf("Failed to connect after %d attempts\n", max_speaker_retries);
                UAC::stop_streaming_safe();
                UAC::next_state = UAC::ERROR;
                speaker_retries = 0;
            } else if (speaker_retries > 0) {
                printf("Timeout waiting for speaker to be ready attempt %d/%d\n", speaker_retries + 1, max_speaker_retries);
                UAC::stop_streaming_safe(); 
                UAC::next_state = UAC::INITIALIZED;
                speaker_retries++;
            } else {
                printf("Timeout waiting for speaker to be ready attempt 1\n");
                UAC::next_state = UAC::CONNECTED;
                speaker_retries++;
            }
            break;

        case UAC::READY:
            UAC::next_state = UAC::ALLOC;
            break;

        case UAC::ALLOC:
            if (!UAC::s_data0 || !UAC::s_data1 || !UAC::s_buffer.setup) {
                printf("Failed to allocate memory for s_data or s_setup\n");
                UAC::next_state = UAC::ERROR;
            } else if (UAC::s_data0->outputs[0].channelBuffers16[0] == nullptr || UAC::s_data1->outputs[0].channelBuffers16[0] == nullptr) {
                printf("Failed to allocate memory for output buffer\n");
                UAC::destroy_process_data(*UAC::s_data0);
                UAC::destroy_process_data(*UAC::s_data1);
                UAC::next_state = UAC::ERROR;
            } else if (UAC::s_data0->outputs[0].channelBuffers16 == nullptr || UAC::s_data1->outputs[0].channelBuffers16 == nullptr) {
                printf("Failed to allocate memory for output channels\n");
                UAC::destroy_process_data(*UAC::s_data0);
                UAC::destroy_process_data(*UAC::s_data1);
                UAC::next_state = UAC::ERROR;
            } else if (UAC::s_data0->outputs == nullptr || UAC::s_data1->outputs == nullptr) {
                printf("Failed to allocate memory for output buses\n");
                UAC::destroy_process_data(*UAC::s_data0);
                UAC::destroy_process_data(*UAC::s_data1);
                UAC::next_state = UAC::ERROR;
            } else {
                printf("===================================================\n");
                printf("UAC memory allocated\n");
                printf("===================================================\n");
                UAC::next_state = UAC::HOOK;
            }
            break;

        case UAC::HOOK:
            if ((bits & BIT3_SPK_START) == 0) {
                printf("Timeout waiting for BIT3_SPK_START in HOOK, transitioning to ERROR\n");
                UAC::next_state = UAC::ERROR;
            } else {
                printf("Starting audio hook...\n");
                // Start audio hook 
                UAC::audio_hook();
                UAC::isActive = true;
                UAC::set_speaker_volume(40);
                UAC::next_state = UAC::IDLE;   
            }
            break; 

        case UAC::ERROR:
            UAC::next_state = UAC::IDLE;
            break;
        }
    }
}

void UAC::stream_state_changed_cb(usb_stream_state_t event, void *arg) {
    static uint32_t last_event_time = 0;
    if (UAC::s_evt_handle == nullptr) {
        printf("Event group handle is NULL in state callback\n");
        return;
    }
    uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
    if (current_time - last_event_time < 100) {  // 100ms debounce
        printf("Ignoring rapid state change, possible bounce\n");
        return;
    }
    last_event_time = current_time;
    switch (event) {
    case STREAM_CONNECTED: {
        printf("STREAM_CONNECTED event received\n");
        // Clear any stale state
        xEventGroupClearBits(UAC::s_evt_handle, BIT3_SPK_START | BIT4_SPK_RESET);
        // Stop streaming if it was running
        if (UAC::isActive) {
            esp_err_t stop_ret = usb_streaming_stop();
            vTaskDelay(pdMS_TO_TICKS(1000));
            if (stop_ret == ESP_OK) {
                UAC::isActive = false;
            } else {
                printf("Failed to stop streaming: %s\n", esp_err_to_name(stop_ret));
                UAC::isActive = false;
                UAC::stop();
                return;
            }
        }
        // Get UAC stream context
        size_t frame_size = 0;
        size_t frame_index = 0;
        uac_frame_size_list_get(STREAM_UAC_SPK, NULL, &frame_size, &frame_index);
        // Verify UAC context
        if (frame_size) {
            printf("UAC SPK: get frame list size = %u, current = %u\n", frame_size, frame_index);
            uac_frame_size_t *spk_frame_list = (uac_frame_size_t *)malloc(frame_size * sizeof(uac_frame_size_t));
            uac_frame_size_list_get(STREAM_UAC_SPK, spk_frame_list, NULL, NULL);
            uac_frame_size_t &frame = spk_frame_list[frame_index];
            for (size_t i = 0; i < frame_size; i++) {
                printf("\t [%u] ch_num = %u, bit_resolution = %u, samples_frequence = %" PRIu32 ", samples_frequence_min = %" PRIu32 ", samples_frequence_max = %" PRIu32,
                    i, spk_frame_list[i].ch_num, spk_frame_list[i].bit_resolution, spk_frame_list[i].samples_frequence,
                    spk_frame_list[i].samples_frequence_min, spk_frame_list[i].samples_frequence_max);
            }
            // Update UAC config
            UAC::s_spk_samples_frequence = frame.samples_frequence;
            UAC::s_spk_ch_num = frame.ch_num;
            UAC::s_spk_bit_resolution = frame.bit_resolution;
            // Free the frame list as soon as we're done with it
            free(spk_frame_list);
            spk_frame_list = nullptr;
            // Use the stored values
            bool format_changed = new_format(UAC::s_spk_samples_frequence, UAC::s_spk_ch_num, UAC::s_spk_bit_resolution);
            if (format_changed) {
                // Recompute buffer size for new format
                UAC::s_buffer_size = (UAC::s_spk_samples_frequence / BUFFER_DIVISOR) * (UAC::s_spk_bit_resolution / 8) * UAC::s_spk_ch_num;
                // Configure UAC with the new format
                uac_config_t uac_config = {};
                uac_config.spk_ch_num = UAC::s_spk_ch_num;
                uac_config.spk_bit_resolution = UAC::s_spk_bit_resolution;
                uac_config.spk_samples_frequence = UAC::s_spk_samples_frequence;
                // Enlarge ring buffer on reconfig as well
                uac_config.spk_buf_size = UAC::s_buffer_size * 4;
                uac_config.flags = 0;  // Don't use SUSPEND_AFTER_START
                // Ensure we're not in the middle of a state change
                vTaskDelay(pdMS_TO_TICKS(100));
                // Try to configure with retries
                esp_err_t ret = ESP_FAIL;
                const int max_init_retries = 3;
                bool init_success = false;
                for (int i = 0; i < max_init_retries && !init_success; i++) {
                    ret = uac_streaming_config(&uac_config);
                    if (ret != ESP_OK) {
                        printf("Failed to configure UAC (attempt %d/%d): %s...\n", i + 1, max_init_retries, esp_err_to_name(ret));
                        vTaskDelay(pdMS_TO_TICKS(100 * (i + 1))); // Exponential backoff
                    } else {
                        init_success = true;
                    }
                }
                if (!init_success) {
                    printf("Giving up after %d attempts to configure UAC\n", max_init_retries);
                    UAC::isActive = false;
                    UAC::stop();
                    return;
                } else {
                    // Signal reset so audio task can reallocate safely
                    xEventGroupSetBits(UAC::s_evt_handle, BIT4_SPK_RESET);
                    printf("\t UAC SPK: use frame[%u] ch_num = %" PRIu32 ", bit_resolution = %" PRIu32 ", samples_frequence = %" PRIu32, frame_index, UAC::s_spk_ch_num, UAC::s_spk_bit_resolution, UAC::s_spk_samples_frequence);
                }
            }
            // Always set the speaker start bit, even if format change failed
            xEventGroupSetBits(UAC::s_evt_handle, BIT3_SPK_START);
        } else {
            printf("No UAC frame received\n");
        } 
        break;
    }
    case STREAM_DISCONNECTED: {
        printf("STREAM_DISCONNECTED event received\n");
        // Clear any pending bits
        xEventGroupClearBits(UAC::s_evt_handle, BIT3_SPK_START);
        // Signal reset and let the audio/task state machine handle cleanup safely
        xEventGroupSetBits(UAC::s_evt_handle, BIT4_SPK_RESET);
        // Optionally stop streaming; task will restart as needed
        if (UAC::isStreaming) {
            usb_streaming_stop();
            UAC::isStreaming = false;
        }
        break;
    }
    default:
        printf("Unhandled event: %d\n", event);
        // No need to restart streaming for unknown events
        break;
    }
    return;
}

esp_err_t UAC::start() {
    // Create sync primitives once
    if (!s_buf_mutex) s_buf_mutex = xSemaphoreCreateMutex();
    if (!s_sem_data_ready) s_sem_data_ready = xSemaphoreCreateBinary();
    if (!s_sem_space_available) s_sem_space_available = xSemaphoreCreateBinary();

    if (!s_buf_mutex || !s_sem_data_ready || !s_sem_space_available) {
        printf("Failed to create sync primitives\n");
        return ESP_FAIL;
    }
    // Initially: writer has no data; producer has space
    xSemaphoreGive(s_sem_space_available);  // set to 1
    // s_sem_data_ready remains 0

    BaseType_t task_ret;
    usb_otg_event_group = xEventGroupCreate();
    if (usb_otg_event_group == NULL) {
        return ESP_FAIL;
    }
    printf("Starting usb audio task\n");
    task_ret = xTaskCreatePinnedToCore(UAC::task_uac, "task_uac", 4000, NULL, UAC_TASK_PRIORITY, &UAC::task_uac_handle, 1);
    if (task_ret != pdTRUE) {
        printf("Failed to create UAC task\n");
        vEventGroupDelete(usb_otg_event_group);
        return ESP_FAIL;
    }
	EventBits_t bits = xEventGroupWaitBits(
        usb_otg_event_group,
        UAC_INIT_PASS_BIT | UAC_INIT_FAIL_BIT,
        pdTRUE,
        pdFALSE,
        pdMS_TO_TICKS(6000));
    if (bits & UAC_INIT_PASS_BIT) {
        printf("Starting processing task\n");
        task_ret = xTaskCreatePinnedToCore(UAC::task_dsp, "task_dsp", 4000, NULL, DSP_TASK_PRIORITY, NULL, 0);
        if (task_ret != pdTRUE) {
            printf("Failed to create DSP task\n");
            vEventGroupDelete(usb_otg_event_group);
            return ESP_FAIL;
        }
        return ESP_OK;
    } else if (bits & UAC_INIT_FAIL_BIT) {
        printf("UAC initialization failed\n");    
        vEventGroupDelete(usb_otg_event_group);
        return ESP_FAIL;
    } else {
        UAC::stop();
        printf("UAC initialization timeout\n");
        vEventGroupDelete(usb_otg_event_group);
        return ESP_ERR_TIMEOUT;
    }
}

esp_err_t UAC::stop() {
    esp_err_t ret = ESP_OK;
    
    // Unregister state change callback first
    usb_streaming_state_register(NULL, NULL);
    
    // Ensure streaming is properly stopped
    if (UAC::isStreaming) {
        ret = stop_streaming_safe();
        if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
            printf("Warning: Failed to stop streaming during UAC stop: %s\n", esp_err_to_name(ret));
            // Continue with cleanup even if stop fails
        }
    }
    
    // Delete the task if it exists
    if (UAC::task_uac_handle != NULL) {
        vTaskDelete(UAC::task_uac_handle);
        UAC::task_uac_handle = NULL;
    }
    
    // Reset state
    UAC::isStreaming = false;
    UAC::current_state = UAC::IDLE;
    UAC::next_state = UAC::IDLE;
    
    // Add a small delay to ensure all resources are released
    vTaskDelay(pdMS_TO_TICKS(200));
    
    return ret;
}