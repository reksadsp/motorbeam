#pragma once

#include <esp_timer.h>
#include "led.h"

using namespace hardware;

class Animation {
    public:
	enum Type { OFF, HIGHLIGHT, FLASH, SPARKLE, BEAM };

    private:
	// Animation parameters
	Type	    type = HIGHLIGHT; // Type of the animation
	LED::side_t side = LED::SIDE_FRONT; // Side of the LED segment to be animated

	static constexpr int baseBrightness = 30; // Base brightness for the animation
	static constexpr int maxBrightness  = 100; // Maximum brightness for the animation

	rgb_t color = { 50, 0, 0 }; // Color of the LED segment to be animated

	int  duration  = 300; // Duration of the animation in milliseconds
	int  startTime = 0; // Start time of the animation
	bool running   = false; // Whether the animation is currently running
	int  ledIndex  = 0; // Index of the LED segment to be animated
	int  ledSize   = 0; // Size of the LED segment to be animated
	int  startPos  = 0; // Start position of the animation

    public:
	Animation(Type type_ = HIGHLIGHT, LED::side_t side_ = LED::SIDE_BOTH, rgb_t color = { 50, 0, 0 }, int ledIndex_ = 0, int ledSize_ = 0) :
		type(type_), side(side_), color(color), ledIndex(ledIndex_), ledSize(ledSize_) {
	}

	void start(int pos);
	void stop();
	void show();

	static void bootAnimation();

	bool isRunning() {
		return running;
	}

	void setDuration(int duration) {
		this->duration = duration;
	}

	void setType(Type type) {
		this->type = type;
	}

	Type getType() const {
		return type;
	}

	void setSide(LED::side_t side) {
		this->side = side;
	}

	LED::side_t getSide() const {
		return side;
	}

	void setColor(rgb_t color) {
		color = color;
	}

	rgb_t getColor() const {
		return color;
	}

	void setLedIndex(int index) {
		ledIndex = index;
	}
	int getLedIndex() const {
		return ledIndex;
	}
	void setLedSize(int size) {
		ledSize = size;
	}

    private:
	// Get the current time in milliseconds
	int now() {
		return esp_timer_get_time() / 1000;
	}

	static float cosLED(float);

	void showSegment();
	void showHighlight();
	void showFlash();
	void showSparkle();
	void showBeam();
};
