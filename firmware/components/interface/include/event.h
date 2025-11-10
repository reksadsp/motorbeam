/*
 * event.h
 *
 *  Created on: Jan 5, 2024
 *      Author: flori
 */

#ifndef COMPONENTS_INTERFACE_INCLUDE_EVENT_H_
#define COMPONENTS_INTERFACE_INCLUDE_EVENT_H_

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace interface {

struct Event_t {
	enum type_t { HIT, TOUCH_ON, TOUCH_OFF, BTN_PRESSED, BTN_RELEASED, BTN_HOLD, BTN_HOLDRELEASE, BTN_LONG, TRIGGER_ON, TRIGGER_OFF, TYPE_END } type;
	int   ID       = 0;
	float position = 0;
	float force    = 0;
};

}

#endif /* COMPONENTS_INTERFACE_INCLUDE_EVENT_H_ */
