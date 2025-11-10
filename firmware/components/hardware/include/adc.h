#pragma once

#include "esp_adc/adc_continuous.h"
#include "esp_adc/adc_oneshot.h"

namespace hardware {

class ADC {
    public:
	static constexpr int oversampling   = 2;
	static constexpr int sampleFreq	    = 2 * 83333;
	static constexpr int numMuxChannels = 4;
	static constexpr int numAdcChannels = 10;
	static constexpr int bufferLenBytes = SOC_ADC_DIGI_RESULT_BYTES * oversampling * numAdcChannels; // 4 bytes per sampled data point

    private:
	static adc_continuous_handle_t	 adc1Handle;
	static adc_oneshot_unit_handle_t adc2Handle;

	static uint8_t adcResult[bufferLenBytes];

	static int sensorVals[numMuxChannels * numAdcChannels];

    private:
	static int buffer[numAdcChannels];

    public:
	static void start();
	static void run(void *);

	static void init();

	static void init_digi_hal();

	static void start_digi();

	static void update();

	static int readADC2(int channel = 0);

	static inline int *getBuffer() {
		return &sensorVals[0];
	}
};

}
