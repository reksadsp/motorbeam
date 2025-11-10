#include <activepoint.h>
#include <sensor.h>
#include <esp_log.h>

namespace interface {

void ActivePoint_t::update(float pos, float force) {
	currentPos   = pos;
	currentForce = force;
	// int deltaratio =  prevForce / currentForce;
	switch (state) {
	case READY:

		if (currentForce > Sensor::threshold) {
			prevForce = currentForce;
			prevPos	  = currentPos;
			state	  = DETECTING;
			startTime = now();
		}
		break;

	case DETECTING:

		// if (currentForce > Sensor::threshold && deltaratio > 1) {
		// 	Sensor::generateEvent(Event_t::HIT, prevPos, prevForce);
		// 	prevForce = (currentForce + (deltaratio*currentForce)/2);
		// 	prevPos	  = currentPos;
		if (currentForce > prevForce) {
			prevForce = currentForce;
			prevPos	  = currentPos;
		} else if (currentForce < Sensor::threshold) {
			Sensor::generateEvent(Event_t::HIT, prevPos, prevForce);
			prevForce = 0.f;
			prevPos	  = 0.f;
			state	  = WAIT;
		}

		if (abs(int(now() - startTime)) > Sensor::pressTimeMs) {
			state = PRESSED;
		}
		break;

	case PRESSED:
		if (currentForce > Sensor::chokeThreshold) {
			uint32_t now_ = now();
			if (abs(int(now_ - lastUpdateTime)) > Sensor::updateTimeMs) {
				Sensor::generateEvent(Event_t::TOUCH_ON, currentPos, currentForce);
				lastUpdateTime = now_;
			}
		} else {
			Sensor::generateEvent(Event_t::TOUCH_OFF, prevPos, 0.f);
			state = WAIT;
		}
		break;

	case WAIT:
		waitCounter++;
		if (waitCounter > Sensor::waitTicks) {
			state	    = READY;
			waitCounter = 0;
		}
	}
}

}