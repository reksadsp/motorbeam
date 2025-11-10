/*
 * adc.cpp
 *
 *  Created on: Aug 2, 2023
 *      Author: flori
 */

#include <string.h>
#include <stdio.h>
#include <adc.h>
#include <gpio.h>
#include "sdkconfig.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "tracker.h"
#include <esp_rom_sys.h>
#include "hal/adc_ll.h"
#include "hal/sar_ctrl_ll.h"
#include "hal/adc_hal.h"
#include "adc_continuous_internal.h"
#include "gdma_priv.h"

namespace hardware {

static adc_channel_t channel[ADC::numAdcChannels] = { ADC_CHANNEL_0, ADC_CHANNEL_1, ADC_CHANNEL_2, ADC_CHANNEL_3, ADC_CHANNEL_4,
						      ADC_CHANNEL_5, ADC_CHANNEL_6, ADC_CHANNEL_7, ADC_CHANNEL_8, ADC_CHANNEL_9 };

int ADC::sensorVals[numMuxChannels * numAdcChannels];
int muxIndex = 0;

TaskHandle_t s_task_handle;

uint8_t ADC::adcResult[bufferLenBytes] = { 0 };

adc_continuous_handle_t	  ADC::adc1Handle = NULL;
adc_oneshot_unit_handle_t ADC::adc2Handle = NULL;

int ADC::buffer[ADC::numAdcChannels] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

static const char *TAG = "ADC";

// only dummy for initialization, the actual callback is set in init_digi_hal() TODO:: Refactor
static bool IRAM_ATTR s_conv_done_cb(adc_continuous_handle_t handle, const adc_continuous_evt_data_t *edata, void *user_data) {
	return false;
}

static IRAM_ATTR bool adc_custom_cb(gdma_channel_handle_t dma_chan, gdma_event_data_t *event_data, void *user_data) {
	BaseType_t mustYield = pdFALSE;

	//Notify that ADC continuous driver has done enough number of conversions
	vTaskNotifyGiveFromISR(s_task_handle, &mustYield);

	return (mustYield == pdTRUE);
}

static void adc_oneshot_init(adc_oneshot_unit_handle_t *out_handle) {
	ESP_LOGI(TAG, "ADC oneshot init");

	//-------------ADC2 Init---------------//
	adc_oneshot_unit_handle_t   handle;
	adc_oneshot_unit_init_cfg_t init_config = {
		.unit_id  = ADC_UNIT_2,
		.ulp_mode = ADC_ULP_MODE_DISABLE,
	};
	ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config, &handle));

	//-------------ADC2 Config---------------//
	adc_oneshot_chan_cfg_t config = {
		.atten	  = ADC_ATTEN_DB_6,
		.bitwidth = ADC_BITWIDTH_DEFAULT,
	};
	ESP_ERROR_CHECK(adc_oneshot_config_channel(handle, ADC_CHANNEL_0, &config));
	ESP_ERROR_CHECK(adc_oneshot_config_channel(handle, ADC_CHANNEL_1, &config));
	ESP_ERROR_CHECK(adc_oneshot_config_channel(handle, ADC_CHANNEL_2, &config));

	*out_handle = handle;
}

static bool check_valid_data(const adc_digi_output_data_t *data) {
	if (data->type2.channel >= SOC_ADC_CHANNEL_NUM(ADC_UNIT_1)) {
		return false;
	}
	return true;
}

void ADC::start() {
	xTaskCreatePinnedToCore(run, "ADC", 4000, nullptr, 24, nullptr, 1);
}

void ADC::run(void *) {
	// for ADC2 / trigger
	adc_oneshot_init(&adc2Handle);

	// init dedicated GPIO pins from ADC task
	GPIO::init_dedic();

	// init ADC1
	init();

	while (true) {
		for (int muxCh = 0; muxCh < numMuxChannels; muxCh++) {
			muxIndex = muxCh;

			ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

			GPIO::setMux(0, (muxIndex + 1) & 0x1);
			GPIO::setMux(1, ((muxIndex + 1) & 0x2) >> 1);

			update();

			start_digi();

			for (int adcCh = 0; adcCh < numAdcChannels; adcCh++) {
				sensorVals[muxCh + adcCh * numMuxChannels] = 4095 - buffer[adcCh];
			}
		}
		/*
		for (int i = 0; i < numMuxChannels * numAdcChannels; i++) {
			printf("%d ", sensorVals[i]);
		}
		printf("\n");
		*/
		interface::Tracker::analyze();
	}
}

int ADC::readADC2(int channel) {
	adc_channel_t adcChannel = (adc_channel_t)channel;

	int outRaw;
	if (adc_oneshot_read(adc2Handle, adcChannel, &outRaw) == ESP_OK) {
		return outRaw;
	} else {
		ESP_LOGW(TAG, "ADC2 read failed");
		return 0;
	}
}

void ADC::init_digi_hal() {
	ESP_LOGI(TAG, "ADC continuous init");
	adc_continuous_handle_t handle = NULL;

	adc_continuous_handle_cfg_t adc_config = {
		.max_store_buf_size = bufferLenBytes,
		.conv_frame_size    = bufferLenBytes,
	};

	ESP_ERROR_CHECK(adc_continuous_new_handle(&adc_config, &handle));

	adc_continuous_config_t dig_cfg = {
		.sample_freq_hz = ADC::sampleFreq,
		.conv_mode	= ADC_CONV_SINGLE_UNIT_1,
		.format		= ADC_DIGI_OUTPUT_FORMAT_TYPE2,
	};

	adc_digi_pattern_config_t adc_pattern[SOC_ADC_PATT_LEN_MAX] = { 0 };
	dig_cfg.pattern_num					    = numAdcChannels;
	for (int i = 0; i < numAdcChannels; i++) {
		uint8_t ch		 = channel[i];
		adc_pattern[i].atten	 = ADC_ATTEN_DB_11;
		adc_pattern[i].channel	 = ch;
		adc_pattern[i].unit	 = ADC_UNIT_1;
		adc_pattern[i].bit_width = SOC_ADC_DIGI_MAX_BITWIDTH;
	}
	dig_cfg.adc_pattern = adc_pattern;
	ESP_ERROR_CHECK(adc_continuous_config(handle, &dig_cfg));

	gdma_rx_channel_t *rx_chan = __containerof(handle->rx_dma_channel, gdma_rx_channel_t, base);
	rx_chan->on_recv_eof	   = adc_custom_cb;

	adc1Handle = handle;
}

void ADC::start_digi() {
	adc_hal_digi_start(&adc1Handle->hal, adc1Handle->rx_dma_buf);

	// set conversion limit to stop after reading all channels once
	adc_ll_digi_set_convert_limit_num(oversampling * numAdcChannels);
	adc_ll_digi_convert_limit_enable(true);
}

void ADC::init() {
	memset(adcResult, 0xcc, bufferLenBytes);

	s_task_handle = xTaskGetCurrentTaskHandle();

	init_digi_hal();

	adc_continuous_evt_cbs_t cbs = {
		.on_conv_done = s_conv_done_cb,
	};

	ESP_LOGI(TAG, "Start ADC Conversion");
	ESP_ERROR_CHECK(adc_continuous_register_event_callbacks(adc1Handle, &cbs, NULL));
	ESP_ERROR_CHECK(adc_continuous_start(adc1Handle));

	// set conversion limit to stop after reading all channels once
	adc_ll_digi_set_convert_limit_num(2 * numAdcChannels);
	adc_ll_digi_convert_limit_enable(true);

	GPIO::setMux(0, 0);
	GPIO::setMux(1, 0);
}

void ADC::update() {
	dma_descriptor_t *current_desc = NULL;
	uint8_t		*data	       = (uint8_t *)adc1Handle->rx_dma_buf;

	for (int i = 0; i < SOC_ADC_DIGI_RESULT_BYTES * numAdcChannels; i += SOC_ADC_DIGI_RESULT_BYTES) {
		adc_digi_output_data_t *p = (adc_digi_output_data_t *)&data[i];
		buffer[p->type2.channel]  = p->type2.data;
	}
	// read_rtc();
}
}
