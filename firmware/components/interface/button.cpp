/*
 * button.cpp
 *
 *  Created on: Jan 9, 2024
 *      Author: flori
 */

#include "button.h"
#include <gpio.h>
#include <esp_log.h>

using namespace hardware;

namespace interface {

int Button::numbInstances = 0;

Button::Button() {
	id = numbInstances++;
}

void Button::init(QueueHandle_t queue) {
	eventQueue = queue;
	state	   = GPIO::get(id) ? LO : HI;
}

Button::State_t Button::getState() const {
	return state;
}

void Button::update() {
	State_t newState = GPIO::get(id) ? LO : HI;

	if (newState != state) {
		if (newState == HI) {
			generateEvent(Event_t::BTN_PRESSED);
			pressTime = xTaskGetTickCount();
			sentHold  = false;
			sentLong  = false;
		} else if (!ignoreRelease) {
			//if (sysclock.now()-lastReleaseTime < doubleTime) generateEvent(Event_t::BTN_DOUBLE);
			generateEvent(Event_t::BTN_RELEASED);
			lastReleaseTime = xTaskGetTickCount();
		} else {
			generateEvent(Event_t::BTN_HOLDRELEASE);
		}
		ignoreRelease = false;
		state	      = newState;
	}

	if (xTaskGetTickCount() - pressTime > holdTime && state == HI) {
		if (!sentHold)
			generateEvent(Event_t::BTN_HOLD);
		sentHold      = true;
		ignoreRelease = true;
	}
	if (xTaskGetTickCount() - pressTime > 4 * holdTime && state == HI) {
		if (!sentLong)
			generateEvent(Event_t::BTN_LONG);
		sentLong      = true;
		pressTime     = xTaskGetTickCount();
		ignoreRelease = true;
	}
}

void Button::generateEvent(Event_t::type_t type) {
	Event_t event;

	event.type     = type;
	event.ID       = id;
	event.position = -1;

	// Send an event to queue.  Wait for 10 ticks for space to become available if necessary.
	if (xQueueSendToBack(eventQueue, &event, (TickType_t)10) != pdPASS) {
		ESP_LOGE("Sensor", "Event queue full");
	}
}

} // namespace Interface
