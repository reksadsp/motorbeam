#pragma once

#include <event.h>
#include <esp_timer.h>

namespace interface {

// struct for gesture detection
class ActivePoint_t {
    private:
	enum State_t { READY, DETECTING, PRESSED, WAIT };

	State_t state;

	float currentForce = 0.f;
	float currentPos   = 0.f;

	float prevForce = 0.f;
	float prevPos	= 0.f;

	uint32_t startTime	= 0;
	uint32_t lastUpdateTime = 0;

	int waitCounter = 0;

    public:
	void update(float pos, float force);

	float getPosition() {
		return currentPos;
	}

	float getForce() {
		return currentForce;
	}

	// returns current time in milliseconds
	static uint32_t now() {
		return esp_timer_get_time() / 1000;
	}
};

}