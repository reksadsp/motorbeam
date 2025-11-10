#pragma once

#include <led_strip_spi.h>

namespace hardware {
class LED {
    public:
	enum side_t { SIDE_FRONT, SIDE_BACK, SIDE_BOTH };

	static constexpr int numPixel = 144;

    private:
	static constexpr int spiClkSpeed = 10000000; // 10Mhz
	static constexpr int spiClkPin	 = 45;
	static constexpr int spiDatPin	 = 46;

	static constexpr rgb_t black = { 0, 0, 0 };

	struct led_t {
		rgb_t color	 = black;
		int   brightness = 0;
	};

	static led_t ledBuffer[numPixel];

	static led_strip_spi_t strip;

    public:
	static void init();

	static void setPixel(int idx, int brightness, rgb_t color);
	static void setPixel(side_t side, int idx, int brightness, rgb_t color);

	// add value to existing pixel
	static void addPixel(int idx, int brightness, rgb_t color);
	static void addPixel(side_t side, int idx, int brightness, rgb_t color);

	static void touchAnimation(side_t side, int pos, int brightness, rgb_t color, int width);

	static void fillSegment(side_t side, int start, int length, int brightness, rgb_t color);
	static void blackout();
	static void flush();
};

}