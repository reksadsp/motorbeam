/*
 * led.cpp
 *
 *  Created on: Aug 2, 2023
 *      Author: flori
 */

#include <led.h>
#include <esp_log.h>
#include <power.h>
#include <settings.h>

namespace hardware {

led_strip_spi_t LED::strip = LED_STRIP_SPI_DEFAULT();

LED::led_t LED::ledBuffer[numPixel];

void scale_rgb(rgb_t &color, int &brightness) {
	// if brightness is lower than 50 dim the colours
	if (brightness < 50) {
		color.r	   = (color.r * 2 * brightness) / 100;
		color.g	   = (color.g * 2 * brightness) / 100;
		color.b	   = (color.b * 2 * brightness) / 100;
		brightness = 50;
	}

	int sum = color.r + color.g + color.b;
	if (sum > 255) {
		color.r = (color.r * 255) / sum;
		color.g = (color.g * 255) / sum;
		color.b = (color.b * 255) / sum;
	}
}

void LED::init() {
	static spi_device_handle_t device_handle;

	ESP_ERROR_CHECK(led_strip_spi_install());
	strip.sclk_io_num     = spiClkPin;
	strip.mosi_io_num     = spiDatPin;
	strip.length	      = numPixel;
	strip.device_handle   = device_handle;
	strip.max_transfer_sz = LED_STRIP_SPI_BUFFER_SIZE(numPixel);
	strip.clock_speed_hz  = spiClkSpeed;

	ESP_ERROR_CHECK(led_strip_spi_init(&strip));

	/* turn off all LEDs */
	ESP_ERROR_CHECK(led_strip_spi_flush(&strip));
}

void LED::setPixel(int idx, int brightness, rgb_t color) {
	int div = 1; // tmp for superbooth
	if (Power::getPowerProfile() == POWER_0_5A) {
		div = 4;
	} else if (Power::getPowerProfile() == POWER_1_5A) {
		div = 2;
	}

	color.r = color.r / div;
	color.g = color.g / div;
	color.b = color.b / div;

	// check for index boundaries
	if (idx >= numPixel || idx < 0) {
		ESP_LOGE("LED", "error: led index out of bound");
		ESP_LOGE("LED", "%d %d", idx, numPixel);
	} else {
		ledBuffer[idx].color	  = color;
		ledBuffer[idx].brightness = brightness;
	}
}

void LED::setPixel(side_t side, int idx, int brightness, rgb_t color) {
	if (brightness > 127) {
		brightness = 127;
	}
	if (brightness < 0) {
		brightness = 0;
	}
	int brightnessFront = brightness * Settings::getBrightnessFront() / 100;
	int brightnessBack  = brightness * Settings::getBrightnessBack() / 100;

	rgb_t colorFront = color;
	rgb_t colorBack	 = color;
	scale_rgb(colorFront, brightnessFront);
	scale_rgb(colorBack, brightnessBack);

	int backIdx  = (numPixel / 2 - 1) - idx;
	int frontIdx = numPixel / 2 + idx;

	if (backIdx < 0 || backIdx >= numPixel / 2 || frontIdx < numPixel / 2 || frontIdx >= numPixel) {
		return;
	}

	switch (side) {
	case 0:
		setPixel(frontIdx, brightness, colorFront);
		break;
	case 1:
		setPixel(backIdx, brightness, colorBack);
		break;
	case 2:
		setPixel(frontIdx, brightness, colorFront);
		setPixel(backIdx, brightness, colorBack);
		break;
	}
}

void LED::addPixel(int idx, int brightness, rgb_t color) {
	// check for index boundaries
	if (idx >= numPixel || idx < 0) {
		ESP_LOGE("LED", "error: led index out of bound");
		ESP_LOGE("LED", "%d %d", idx, numPixel);
	} else {
		ledBuffer[idx].color	  = rgb_add_rgb(ledBuffer[idx].color, color);
		ledBuffer[idx].brightness = ledBuffer[idx].brightness + brightness;

		// saturate brightness
		if (ledBuffer[idx].brightness > 100)
			ledBuffer[idx].brightness = 100;
	}
}

void LED::addPixel(side_t side, int idx, int brightness, rgb_t color) {
	int frontIdx = (numPixel / 2 - 1) - idx;
	int backIdx  = numPixel / 2 + idx;

	if (frontIdx < 0 || frontIdx >= numPixel / 2 || backIdx < numPixel / 2 || backIdx >= numPixel) {
		return;
	}

	switch (side) {
	case 0:
		addPixel(frontIdx, brightness, color);
		break;
	case 1:
		addPixel(backIdx, brightness, color);
		break;
	case 2:
		addPixel(frontIdx, brightness, color);
		addPixel(backIdx, brightness, color);
		break;
	}
}

void LED::fillSegment(side_t side, int start, int length, int brightness, rgb_t color) {
	for (int i = start; i < (start + length); i++) {
		setPixel(side, i, brightness, color);
	}
}

void LED::touchAnimation(side_t side, int pos, int brightness, rgb_t color, int width) {
	if (width == 0)
		return;

	// central pixel
	setPixel(side, pos, brightness, color);

	// fading pixels from center
	for (int i = 1; i < width; i++) {
		float briFact = static_cast<float>(width - i) / static_cast<float>(width);
		int   bri     = static_cast<float>(brightness) * briFact;

		// set LEDs only if brightness is greater then minimum
		if (bri > 10) {
			setPixel(side, pos + i, bri, color);
			setPixel(side, pos - i, bri, color);
		}
	}
}

void LED::blackout() {
	for (int i = 0; i < numPixel; i++) {
		setPixel(i, 0, black);
	}
}

void LED::flush() {
	for (int i = 0; i < numPixel; i++) {
		led_strip_spi_set_pixel_brightness(&strip, i, ledBuffer[i].color, ledBuffer[i].brightness);
	}
	led_strip_spi_flush(&strip);
}
}
