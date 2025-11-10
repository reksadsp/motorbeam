/*
 * gpio.cpp
 *
 *  Created on: Oct 11, 2023
 *      Author: flori
 */

#include <gpio.h>

namespace hardware {

#define GPIO_OUTPUT_IO_0 CONFIG_GPIO_OUTPUT_0
#define GPIO_OUTPUT_IO_1 CONFIG_GPIO_OUTPUT_1
#define GPIO_OUTPUT_IO_2 CONFIG_GPIO_OUTPUT_2
#define GPIO_OUTPUT_IO_3 CONFIG_GPIO_OUTPUT_3
#define GPIO_OUTPUT_IO_4 CONFIG_GPIO_OUTPUT_4
#define GPIO_OUTPUT_IO_5 CONFIG_GPIO_OUTPUT_5

#define GPIO_OUTPUT_PIN_SEL ((1ULL << GPIO_OUTPUT_IO_3))
#define GPIO_OUTPUT_PIN_SEL_MUX ((1ULL << GPIO_OUTPUT_IO_0) | (1ULL << GPIO_OUTPUT_IO_1))

#define GPIO_INPUT_IO_0 CONFIG_GPIO_INPUT_0
#define GPIO_INPUT_IO_1 CONFIG_GPIO_INPUT_1
#define GPIO_INPUT_PIN_SEL ((1ULL << GPIO_INPUT_IO_0) | (1ULL << GPIO_INPUT_IO_1))

dedic_gpio_bundle_handle_t GPIO::bundleA;

void GPIO::init() {
	gpio_reset_pin(GPIO_INPUT_IO_0);
	gpio_reset_pin(GPIO_INPUT_IO_1);

	gpio_reset_pin(GPIO_OUTPUT_IO_2);
	gpio_reset_pin(GPIO_OUTPUT_IO_3);
	gpio_reset_pin(GPIO_OUTPUT_IO_4);
	gpio_reset_pin(GPIO_OUTPUT_IO_5);

	gpio_config_t io_conf = {};
	//disable interrupt
	io_conf.intr_type = GPIO_INTR_DISABLE;
	//set as output mode
	io_conf.mode = GPIO_MODE_OUTPUT;

	//bit mask of the pins that you want to set,e.g.GPIO18/19
	io_conf.pin_bit_mask = GPIO_OUTPUT_PIN_SEL;
	//disable pull-down mode
	io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
	//disable pull-up mode
	io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
	//configure GPIO with the given settings
	gpio_config(&io_conf);

	//enable pull-up mode
	io_conf.pull_up_en = GPIO_PULLUP_ENABLE;

	//set as input mode
	io_conf.mode = GPIO_MODE_INPUT;

	//bit mask of the pins that you want to set,e.g.GPIO18/19
	io_conf.pin_bit_mask = GPIO_INPUT_PIN_SEL;

	gpio_config(&io_conf);
}

void GPIO::init_dedic() {
	gpio_reset_pin(GPIO_OUTPUT_IO_0);
	gpio_reset_pin(GPIO_OUTPUT_IO_1);

	gpio_config_t io_conf = {};
	//disable interrupt
	io_conf.intr_type = GPIO_INTR_DISABLE;
	//set as output mode
	io_conf.mode = GPIO_MODE_OUTPUT;

	//bit mask of the pins that you want to set,e.g.GPIO18/19
	io_conf.pin_bit_mask = GPIO_OUTPUT_PIN_SEL_MUX;
	//disable pull-down mode
	io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
	//disable pull-up mode
	io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
	//configure GPIO with the given settings
	gpio_config(&io_conf);

	// configure MUX GPIO as GPIO Bundle
	const int bundleA_gpios[2] = { CONFIG_GPIO_OUTPUT_0, CONFIG_GPIO_OUTPUT_1 };
	// Create bundleA, output only
	dedic_gpio_bundle_config_t bundleA_config = {
        .gpio_array = bundleA_gpios,
        .array_size = sizeof(bundleA_gpios) / sizeof(bundleA_gpios[0]),
        .flags = {
            .out_en = 1,
        },
    };

	ESP_ERROR_CHECK(dedic_gpio_new_bundle(&bundleA_config, &bundleA));
}

void GPIO::set(int gpio_num, int value) {
	switch (gpio_num) {
	case 0:
		setMux(gpio_num, value);
		break;

	case 1:
		setMux(gpio_num, value);
		break;
	case 2:
		gpio_set_level(GPIO_OUTPUT_IO_2, value);
		break;

	case 3:
		gpio_set_level(GPIO_OUTPUT_IO_3, value);
		break;
	case 4:
		gpio_set_level(GPIO_OUTPUT_IO_4, value);
		break;

	case 5:
		gpio_set_level(GPIO_OUTPUT_IO_5, value);
		break;

	default:
		break;
	}
}

bool GPIO::get(int gpio_num) {
	switch (gpio_num) {
	case 0:
		if (gpio_get_level(GPIO_INPUT_IO_0))
			return true;
		break;

	case 1:
		if (gpio_get_level(GPIO_INPUT_IO_1))
			return true;
		break;

	default:
		break;
	}
	return false;
}
}
