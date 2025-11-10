#pragma once

#include <driver/gpio.h>
#include <driver/dedic_gpio.h>
#include <hal/dedic_gpio_cpu_ll.h>

// MUX select pins
#define CONFIG_GPIO_OUTPUT_0 GPIO_NUM_15
#define CONFIG_GPIO_OUTPUT_1 GPIO_NUM_14

// Debug pins
#define CONFIG_GPIO_OUTPUT_2 GPIO_NUM_26
#define CONFIG_GPIO_OUTPUT_3 GPIO_NUM_47
#define CONFIG_GPIO_OUTPUT_4 GPIO_NUM_33
#define CONFIG_GPIO_OUTPUT_5 GPIO_NUM_34

// Button pins
#define CONFIG_GPIO_INPUT_0 GPIO_NUM_48
#define CONFIG_GPIO_INPUT_1 GPIO_NUM_35

namespace hardware {

class GPIO {
    private:
	static dedic_gpio_bundle_handle_t bundleA;

    public:
	static void init();

	// must be called from ADC-Task
	static void init_dedic();

	static void set(int gpio_num, int value);

	static bool get(int gpio_num);

		// set mux pins high with minimal latency via Dedicated GPIO LL API
        static inline __attribute__((always_inline)) void IRAM_ATTR directWriteHigh(uint32_t mask) {
            // Write 'mask' to bits specified by 'mask' (i.e., set those bits)
            dedic_gpio_cpu_ll_write_mask(mask, mask);
        }
	
		        // clear mux pins with minimal latency via Dedicated GPIO LL API
        static inline __attribute__((always_inline)) void IRAM_ATTR directWriteLow(uint32_t mask) {
            // Write '0' to bits specified by 'mask' (i.e., clear those bits)
            dedic_gpio_cpu_ll_write_mask(mask, 0);
        }
	
	// for dedicated Multiplexer GPIOs
	static inline void IRAM_ATTR setMux(int pin_num, int val) {
		if (val > 0) {
			directWriteHigh(1 << pin_num);
		} else {
			directWriteLow(1 << pin_num);
		}
	}
};

}
