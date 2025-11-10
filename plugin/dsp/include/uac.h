/*
 * SPDX-FileCopyrightText: 2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef COMPONENTS_USBAUDIO_INCLUDE_USBAUDIO_H_
#define COMPONENTS_USBAUDIO_INCLUDE_USBAUDIO_H_

#include "usb_stream.h"

#include "afk_processor.h"
#include "afk_types.h"
#include "esp_plugin.h"

extern const char *TAG;

#define BUFFER_DIVISOR 100          ///< 1/100th of a second = 10ms buffer
#define UAC_TASK_PRIORITY  5
#define BIT3_SPK_START       (0x01 << 3)
#define BIT4_SPK_RESET       (0x01 << 4)

struct ProcessSetup;
struct ProcessData;
class Processor;

//------------------------------------------------------------------------
// USB Audio Class 
//------------------------------------------------------------------------
class UAC {
public:
    static void start();
    static void init();
protected:
    static Processor processor;
    static ProcessSetup* s_setup;
    static ProcessData* s_data;
    static bool stream_state_check(size_t size, size_t index);
    static bool update_process(ProcessSetup* setup, ProcessData* data);
    static void destroy_process(ProcessData* data);
    static bool update_stream(FloatType new_freq, uint32_t new_ch, uint32_t new_bits);
private:
    static void task_uac(void* args);
    static void stream_state_changed_cb(usb_stream_state_t event, void *arg);
};

#endif /* COMPONENTS_USBAUDIO_INCLUDE_USBAUDIO_H_ */